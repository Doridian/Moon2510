// The OpenGL renderer: the functions it puts in the
// renderer's interface (src/renderer.h) and its start and stop. It draws in
// immediate mode, in pixels, with everything already transformed.
//
// The replay check runs under Direct3D and calls none of it: tools/frames.py
// plays it, and compares its frames with the original's.
#ifdef PORT
#include "../port/render/larger.h"
#endif
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "array.h"
#include "cellmarks.h"
#include "liquid.h"
#include "game.h"
#include "meshflags.h"
#include "openglprocs.h"
#include "player.h"
#include "port.h"
#include "renderer.h"
#include "settings.h"
#include "terrain.h"
#include "unitbase.h"
#include "view.h"
#include "globals.h"

// Its names and slots, 355 of them
struct OpenGlProcedure {
    const char *name;
    FARPROC *slot;
};

extern "C" OpenGlProcedure g_OpenGLProcs[355];
extern "C" HMODULE g_hOpenGL;

extern "C" DWORD g_opengl_version;      // OpenGL's version, the major in the high word
extern "C" unsigned g_next_texture_name;  // the next texture's name when glGenTextures gives 0
extern "C" HGLRC g_gl_context;          // the context
extern "C" HDC g_window_dc;             // the window's DC
extern "C" HWND g_opengl_window;        // the window
extern "C" float g_inverse_half_screen_width;  // 1 / half the width

// The depth range: z * scale + offset
extern "C" float g_depth_scale;         // the scale
extern "C" float g_depth_offset;        // the offset

// The mouse on the screen
extern "C" float g_mouse_screen_x;
extern "C" float g_mouse_screen_y;

// Where a pixel lies. The interface is laid out for Direct3D's, whose middles
// are at whole numbers; OpenGL's are half a pixel further, and the original
// draws, and reads the screen, a row lower. At its start the game measures
// what to add to its pictures' edges (measure_picture_edges): nothing by Direct3D, half
// a pixel less by OpenGL, which puts them on pixels' middles. There a picture
// begins a column too far left, with what's beside its part of the texture.
// The port's pixels are Direct3D's, unless original_pixels() says otherwise. A
// 128th less than half gives an edge on a middle to the pixel right of it or
// below, as Direct3D does.
#ifdef PORT
#define ROWS_LOWER original_pixels()
#define PIXEL_MIDDLE (original_pixels() ? 0 : 63 / 128.0)
#else
#define ROWS_LOWER 1
#endif

extern "C" void UnloadOpenGL()
{
    if (g_hOpenGL)
        FreeLibrary(g_hOpenGL);
}

extern "C" int __stdcall LoadOpenGL(const char *name)
{
    g_hOpenGL = LoadLibraryExA(name, 0, 0);
    if (!g_hOpenGL)
        return 0;
    for (int i = 0; i < 355; i++)
        *g_OpenGLProcs[i].slot = GetProcAddress(g_hOpenGL, g_OpenGLProcs[i].name);
    return 1;
}

// The depth range as a frame starts
__forceinline void reset_depth_range()
{
    g_depth_far = 1;
    g_depth_near = 0;
    g_depth_offset = 0;
    g_depth_scale = 1;
}

extern "C" int __stdcall opengl_begin_frame(const Colour *color, int clear)
{
    reset_depth_range();
    g_glClearColor(color->red(), color->green(), color->blue(), color->alpha());
    g_glClearDepth(1);
    if (clear)
        g_glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (g_shade_smoothly)
        g_glShadeModel(GL_SMOOTH);
    else
        g_glShadeModel(GL_FLAT);
    g_glEnable(GL_TEXTURE_2D);
    g_glEnable(GL_COLOR_MATERIAL);
    return 1;
}

extern "C" int __stdcall opengl_end_frame(int show)
{
    g_glFinish();
    if (show)
        return g_wglSwapBuffers(g_wglGetCurrentDC());
    return 1;
}

// The fog. The game works out how much of it each cell in sight has
// (find_cell_fog) whatever draws, 255 none and 0 nothing else, and Direct3D takes a
// vertex's in its specular colour's alpha. The original's OpenGL ignores it, and
// says it can't draw any: the fog of war is black then, not fog, and the distance
// has none (src/terrain.cpp). The port gives a vertex its fog by OpenGL 1.4's
// coordinate, unless original_pixels() says otherwise.
#ifdef PORT
#define NO_FOG 255.0f
static void APIENTRY without_fog(GLfloat) {}
static void (APIENTRY *g_fog_coordinate)(GLfloat) = without_fog;
#define FOG(amount) g_fog_coordinate(amount)
#else
#define FOG(amount)
#endif

// A vertex of g_drawn_vertices's or g_kept_vertices's
#define SEND(v) \
    FOG((v).fog); \
    g_glTexCoord2fv((v).texture_coordinates); \
    g_glColor3f((v).colour.red(), (v).colour.green(), (v).colour.blue());    \
    g_glVertex3fv((v).screen_point.parts)
// The same with its colour's alpha, by which explosions, smoke and marks fade
// away under Direct3D. The original's OpenGL draws them in full to their end.
#ifdef PORT
#define SEND_FADED(v) \
    FOG((v).fog); \
    g_glTexCoord2fv((v).texture_coordinates); \
    if (original_pixels()) \
        g_glColor3fv((v).colour.parts);  \
    else \
        g_glColor4fv((v).colour.parts);  \
    g_glVertex3fv((v).screen_point.parts)
#define SET_ALPHA(v, alpha) (v)->colour.parts[3] = alpha
#else
#define SEND_FADED(v) SEND(v)
#define SET_ALPHA(v, alpha)
#endif

extern "C" void __stdcall opengl_draw_faces(Texture *texture, const MeshFaceArray *faces, int mask)
{
    g_triangles_asked += faces->count;
    if (!g_draws_unlit_faces && (texture->texture_flags & TEXTURE_IS_UNLIT))
        return;
    if (texture->texture_flags & TEXTURE_HAS_ALPHA) {
        for (int i = 0; i < faces->count; i++) {
            const MeshFace *face = &faces->elements[i];
            if (mask & face->face_flags) {
                const ScreenVertex *b = &g_drawn_vertices.elements[face->vertices[1]];
                const ScreenVertex *c = &g_drawn_vertices.elements[face->vertices[2]];
                const ScreenVertex *a = &g_drawn_vertices.elements[face->vertices[0]];
                if ((c->screen_point.y() - b->screen_point.y()) * (b->screen_point.x() - a->screen_point.x())
                        >= (b->screen_point.y() - a->screen_point.y())
                        * (c->screen_point.x() - b->screen_point.x())
                    && !a->is_off_screen && !b->is_off_screen && !c->is_off_screen) {
                    g_kept_vertices.elements[g_kept_face_count
                                             * 3] = g_drawn_vertices.elements[face->vertices[0]];
                    g_kept_vertices.elements[g_kept_face_count * 3
                                             + 1] = g_drawn_vertices.elements[face->vertices[1]];
                    g_kept_vertices.elements[g_kept_face_count * 3
                                             + 2] = g_drawn_vertices.elements[face->vertices[2]];
                    Texture **slot = &g_kept_looks.elements[g_kept_face_count].texture;
                    Texture *old = *slot;
                    *slot = texture;
                    if (texture)
                        texture->references++;
                    if (old)
                        old->release_reference();
                    g_kept_looks.elements[g_kept_face_count].image_index = g_texture_image_index;
                    g_kept_face_count++;
                }
            }
        }
    } else {
        texture->use(g_texture_image_index, 0x1000);
        for (int i = 0; i < faces->count; i++) {
            const MeshFace *face = &faces->elements[i];
            if (mask & face->face_flags) {
                const ScreenVertex *c = &g_drawn_vertices.elements[face->vertices[2]];
                const ScreenVertex *b = &g_drawn_vertices.elements[face->vertices[1]];
                const ScreenVertex *a = &g_drawn_vertices.elements[face->vertices[0]];
                if ((c->screen_point.y() - b->screen_point.y()) * (b->screen_point.x() - a->screen_point.x())
                        >= (b->screen_point.y() - a->screen_point.y())
                        * (c->screen_point.x() - b->screen_point.x())
                    && !(a->is_off_screen | b->is_off_screen | c->is_off_screen)) {
                    g_triangles_drawn++;
                    int second = face->vertices[1];
                    int first = face->vertices[0];
                    int third = face->vertices[2];
                    g_glBegin(GL_TRIANGLES);
                    SEND_FADED(g_drawn_vertices.elements[first]);
                    SEND_FADED(g_drawn_vertices.elements[third]);
                    SEND_FADED(g_drawn_vertices.elements[second]);
                    g_glEnd();
                }
            }
        }
    }
}

extern "C" void __stdcall opengl_set_textured(int on)
{
    if (on)
        g_glEnable(GL_TEXTURE_2D);
    else
        g_glDisable(GL_TEXTURE_2D);
}

// The filter of the texture that's taken. The original's OpenGL gives every
// texture its smaller levels but looks at none of them, so what's far away
// glitters. Direct3D blends the two nearest, and so does the port, unless
// original_pixels() says otherwise.
__forceinline void set_filter(float filter, float smaller)
{
#ifdef PORT
    if (!original_pixels())
        smaller = filter == GL_NEAREST ? GL_NEAREST_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_LINEAR;
#endif
    g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smaller);
    g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
}

__forceinline void set_wrap(float wrap)
{
    g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
}

extern "C" void __stdcall opengl_take_texture(const TextureImage *texture)
{
    g_glEnable(GL_TEXTURE_2D);
    g_glBindTexture(GL_TEXTURE_2D, texture->gl_texture);
#ifdef PORT
    render::note_taken(texture);
    if (texture->larger || g_filter_textures)
#else
    if (g_filter_textures)
#endif
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    if (!(texture->image_flags & IMAGE_HAS_ALPHA)) {
        g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        g_glDisable(GL_BLEND);
    } else {
        g_glEnable(GL_BLEND);
        g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        g_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}

extern "C" void __stdcall opengl_release_texture(TextureImage *texture)
{
    g_glDeleteTextures(1, &texture->gl_texture);
    texture->uploaded_detail = 0;
    texture->gl_texture = 0;
}

extern "C" int __stdcall opengl_upload_texture(TextureImage *texture)
{
    unsigned levels = texture->level_count;
    int size = texture->pixel_count;
    unsigned width = texture->width;
    unsigned height = texture->height;
    const DWORD *pixels = texture->pixels;
    unsigned skip = 0x1000 - texture->detail_to_upload;
    for (unsigned i = 0; i != skip; i++) {
        if (width <= 32 || levels <= 1)
            break;
        pixels += height * width;
        size -= height * width;
        width >>= 1;
        height >>= 1;
        levels--;
    }
#ifdef PORT
    // The player's picture in its place, always in full
    render::Larger larger;
    if (texture->larger && render::read_larger(texture, &larger)) {
        pixels = (const DWORD *)larger.pixels.data();
        width = larger.width;
        height = larger.height;
        levels = larger.levels;
        texture->detail_to_upload = 0x1000;
    }
#endif
    int components = 0;
    if (!(texture->image_flags & IMAGE_HAS_ALPHA))
        components = GL_RGB;
    else if (texture->image_flags & IMAGE_HAS_ONE_BIT_ALPHA)
        components = GL_RGBA;
    else if (texture->image_flags & IMAGE_HAS_FULL_ALPHA)
        components = GL_RGBA;
    g_glEnable(GL_TEXTURE_2D);
    texture->gl_texture = 0;
    g_glGenTextures(1, &texture->gl_texture);
    if (texture->gl_texture == 0)
        texture->gl_texture = g_next_texture_name++;
    if (texture->gl_texture > 0)
        g_glBindTexture(GL_TEXTURE_2D, texture->gl_texture);
#ifdef PORT
    // The levels there are: it goes on to a texel only if it's square
    unsigned last = 0;
    while (last + 1 < levels && width >> (last + 1) && height >> (last + 1))
        last++;
    g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (float)last);
#endif
    for (unsigned level = 0; level < levels; level++) {
        g_glTexImage2D(GL_TEXTURE_2D, level, components, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                       pixels);
        pixels += height * width;
        width >>= 1;
        height >>= 1;
    }
    if (g_filter_textures)
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    set_wrap(GL_REPEAT);
    if (texture->gl_texture > 0)
        g_glBindTexture(GL_TEXTURE_2D, 0);
    texture->uploaded_detail = texture->detail_to_upload;
    return texture->gl_texture > 0;
}

// OpenGL 1.0's, without texture names: uploaded each time it's taken
extern "C" int __stdcall opengl_upload_unnamed_texture(TextureImage *texture)
{
    unsigned width = texture->width;
    unsigned height = texture->height;
    unsigned levels = texture->level_count;
    int size = texture->pixel_count;
    const DWORD *pixels = texture->pixels;
    unsigned skip = 0x1000 - texture->detail_to_upload;
    for (unsigned i = 0; i != skip; i++) {
        if (width <= 32 || levels <= 1)
            break;
        pixels += height * width;
        size -= height * width;
        width >>= 1;
        height >>= 1;
        levels--;
    }
    g_glEnable(GL_TEXTURE_2D);
    texture->gl_texture = 0;
    for (unsigned level = 0; level < levels; level++) {
        g_glTexImage2D(GL_TEXTURE_2D, level, 4, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        pixels += height * width;
        width >>= 1;
        height >>= 1;
    }
    if (g_filter_textures)
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    set_wrap(GL_REPEAT);
    texture->uploaded_detail = 0;
    return 1;
}

// Whether a triangle's vertex can be drawn: not far off the screen, and in
// depth
#ifdef PORT
#define FARTHEST_X farthest_drawn(g_device_width)
#define FARTHEST_Y farthest_drawn(g_device_height)
#else
#define FARTHEST_X 2000
#define FARTHEST_Y 2000
#endif
#define INSIDE(p) \
    ((p)->x() >= -2000 && (p)->x() <= FARTHEST_X && (p)->y() >= -2000 && (p)->y() <= FARTHEST_Y \
     && (p)->z() >= 0 && (p)->z() <= 1)

#define VERTEX(p) g_glVertex3f((p)->x(), (p)->y(), (p)->z() * g_depth_scale + g_depth_offset)

// Whether it doesn't face away
#define FACES(a, b, c) \
    ((b->x() - a->x()) * (c->y() - b->y()) >= (c->x() - b->x()) * (b->y() - a->y()))

extern "C" void __stdcall opengl_draw_opaque_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v)
{
    g_triangles_asked++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        g_triangles_drawn++;
        FOG(NO_FOG);
        g_glBegin(GL_TRIANGLES);
        g_glColor3fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        VERTEX(a);
        g_glColor3fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        VERTEX(b);
        g_glColor3fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_fogged_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    g_triangles_asked++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        g_triangles_drawn++;
        g_glBegin(GL_TRIANGLES);
        g_glColor3fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        FOG(a_fog);
        VERTEX(a);
        g_glColor3fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        FOG(b_fog);
        VERTEX(b);
        g_glColor3fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        FOG(c_fog);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_alpha_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog, float alpha)
{
    g_triangles_asked++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        g_triangles_drawn++;
        g_glBegin(GL_TRIANGLES);
        g_glColor4f(a_color->red(), a_color->green(), a_color->blue(), alpha);
        g_glTexCoord2f(a_u, a_v);
        FOG(a_fog);
        VERTEX(a);
        g_glColor4f(b_color->red(), b_color->green(), b_color->blue(), alpha);
        g_glTexCoord2f(b_u, b_v);
        FOG(b_fog);
        VERTEX(b);
        g_glColor4f(c_color->red(), c_color->green(), c_color->blue(), alpha);
        g_glTexCoord2f(c_u, c_v);
        FOG(c_fog);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_facing_fogged_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    g_triangles_asked++;
    if (FACES(a, b, c) && INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        g_triangles_drawn++;
        g_glBegin(GL_TRIANGLES);
        g_glColor3fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        FOG(a_fog);
        VERTEX(a);
        g_glColor3fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        FOG(b_fog);
        VERTEX(b);
        g_glColor3fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        FOG(c_fog);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_tinted_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v)
{
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        FOG(NO_FOG);
        g_glBegin(GL_TRIANGLES);
        g_glColor4fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        VERTEX(a);
        g_glColor4fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        VERTEX(b);
        g_glColor4fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_coloured_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        g_glBegin(GL_TRIANGLES);
        g_glColor4fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        FOG(a_fog);
        VERTEX(a);
        g_glColor4fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        FOG(b_fog);
        VERTEX(b);
        g_glColor4fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        FOG(c_fog);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_draw_facing_tinted_triangle(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    if (INSIDE(a) && INSIDE(b) && INSIDE(c) && FACES(a, b, c)) {
        g_glBegin(GL_TRIANGLES);
        g_glColor4fv(a_color->parts);
        g_glTexCoord2f(a_u, a_v);
        FOG(a_fog);
        VERTEX(a);
        g_glColor4fv(b_color->parts);
        g_glTexCoord2f(b_u, b_v);
        FOG(b_fog);
        VERTEX(b);
        g_glColor4fv(c_color->parts);
        g_glTexCoord2f(c_u, c_v);
        FOG(c_fog);
        VERTEX(c);
        g_glEnd();
    }
}

extern "C" void __stdcall opengl_blend_off()
{
    g_glDisable(GL_BLEND);
}

extern "C" void __stdcall opengl_blend_adding()
{
    g_glEnable(GL_BLEND);
    g_glBlendFunc(GL_ONE, GL_ONE);
}

extern "C" void __stdcall opengl_blend_alpha()
{
    g_glEnable(GL_BLEND);
    g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    g_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

extern "C" void __stdcall opengl_write_depth(int on)
{
    g_glDepthMask(on);
}

extern "C" void __stdcall opengl_test_depth(int test)
{
    g_glDepthFunc(test ? GL_LEQUAL : GL_ALWAYS);
}

extern "C" void __stdcall opengl_set_texture_repeat(int repeat)
{
    if (repeat)
        set_wrap(GL_REPEAT);
    else
#ifdef PORT
        // Its edge goes on, as Direct3D's does: GL_CLAMP mixes black into it
        set_wrap(original_pixels() ? GL_CLAMP : GL_CLAMP_TO_EDGE);
#else
        set_wrap(GL_CLAMP);
#endif
}

extern "C" int __stdcall opengl_mouse_on_faces(const MeshFaceArray *faces)
{
    int count = faces->count;
    for (int i = 0; i < count; i++) {
        const MeshFace *face = &faces->elements[i];
        const ScreenVertex *a = &g_drawn_vertices.elements[face->vertices[0]];
        if (a->is_off_screen)
            continue;
        const ScreenVertex *b = &g_drawn_vertices.elements[face->vertices[1]];
        if (b->is_off_screen)
            continue;
        const ScreenVertex *c = &g_drawn_vertices.elements[face->vertices[2]];
        if (c->is_off_screen)
            continue;
        float ax = a->screen_point.x(), ay = a->screen_point.y();
        float bx = b->screen_point.x(), by = b->screen_point.y();
        float cx = c->screen_point.x(), cy = c->screen_point.y();
        float x = g_mouse_screen_x, y = g_mouse_screen_y;
        if ((cy - by) * (bx - ax) - (by - ay) * (cx - bx) > 0
            && (by - ay) * (ax - x) - (ay - y) * (bx - ax) > 0
            && (cy - by) * (bx - x) - (by - y) * (cx - bx) > 0
            && (ay - cy) * (cx - x) - (cy - y) * (ax - cx) > 0)
            return 1;
    }
    return 0;
}

extern "C" void __stdcall opengl_draw_kept_faces(int unused)
{
    Texture *texture = 0;
    int image = 0;
    BOOL first = TRUE;
    for (int i = 0; i < g_kept_face_count; i++) {
        if (!g_kept_vertices.elements[i * 3].is_off_screen
            && !g_kept_vertices.elements[i * 3 + 1].is_off_screen
            && !g_kept_vertices.elements[i * 3 + 2].is_off_screen) {
            KeptLook *kept = &g_kept_looks.elements[i];
            if (kept->texture != texture || image != kept->image_index || first) {
                first = FALSE;
                kept->texture->use(kept->image_index, 0x1000);
            }
            texture = kept->texture;
            image = kept->image_index;
            g_triangles_drawn++;
            g_glBegin(GL_TRIANGLES);
            int middle = i * 3 + 1;
            SEND_FADED(g_kept_vertices.elements[middle - 1]);
            SEND_FADED(g_kept_vertices.elements[middle + 1]);
            SEND_FADED(g_kept_vertices.elements[middle]);
            g_glEnd();
        }
    }
}

extern "C" void __stdcall opengl_draw_rectangle(float left, float right, float top, float bottom,
                                                float u_left,
                                                float u_right, float v_top, float v_bottom, DWORD color,
                                                float z)
{
    g_triangles_asked += 2;
    g_triangles_drawn += 2;
#ifdef PORT
    render::find_part(left, right, top, bottom, &u_left, &u_right, &v_top, &v_bottom);
#endif
    top = g_half_screen_height * 2 - top - ROWS_LOWER;
    bottom = g_half_screen_height * 2 - bottom - ROWS_LOWER;
    FOG(NO_FOG);
    g_glBegin(GL_TRIANGLE_FAN);
    float a = (color >> 24) * (1 / 256.0f);
    float b = (color >> 16 & 0xff) * (1 / 256.0f);
    float g = (color >> 8 & 0xff) * (1 / 256.0f);
    float r = (color & 0xff) * (1 / 256.0f);
    g_glColor4f(r, g, b, a);
    g_glTexCoord2f(u_right, v_top);
    g_glVertex3f(right, top, z);
    g_glTexCoord2f(u_left, v_top);
    g_glVertex3f(left, top, z);
    g_glTexCoord2f(u_left, v_bottom);
    g_glVertex3f(left, bottom, z);
    g_glTexCoord2f(u_right, v_bottom);
    g_glVertex3f(right, bottom, z);
    g_glEnd();
}

// Its settings: whether each backend is enumerated ("Graphics/Enumeration")

extern "C" void release_direct3d();                             // Direct3D's objects let go of
extern "C" int show_in_window();                                // the window back in its place
extern "C" int __stdcall size_window_called(int width, int height);  // the window that large inside
extern "C" int show_full_screen();                              // the window over the whole screen
extern "C" void __stdcall move_window_called(int x, int y);     // the window moved there
// The screen's mode set
extern "C" int __stdcall set_display_mode(int width, int height, int bits, int a);

// OpenGL let go of
__forceinline void stop()
{
    g_renderer_running = 0;
    reset_depth_range();
    g_wglMakeCurrent(0, 0);
    g_wglDeleteContext(g_gl_context);
    if (g_window_dc)
        ReleaseDC(g_opengl_window, g_window_dc);
    g_begin_frame = 0;
    g_end_frame = 0;
    g_draw_faces = 0;
    g_set_textured = 0;
    g_take_texture = 0;
    g_upload_texture = 0;
    g_release_texture = 0;
    g_draw_opaque_fogged_triangle = 0;
    g_blend_adding = 0;
    g_blend_off = 0;
    g_blend_alpha = 0;
    g_draw_rectangle = 0;
    UnloadOpenGL();
}

extern "C" void __stdcall stop_opengl(int window)
{
    stop();
    if (window) {
        release_direct3d();
        show_in_window();
    }
}

extern "C" BYTE g_pixel_format_guard;               // g_pixel_format is filled (bit 0)
extern "C" PIXELFORMATDESCRIPTOR g_pixel_format;    // the format asked for
extern "C" PIXELFORMATDESCRIPTOR g_last_pixel_format;  // the last one the driver has

// What a format the player chose doesn't settle: the closest one the driver
// has to 16 bits of colour and of depth. The walk over all of them keeps
// nothing.
extern "C" BOOL __stdcall set_closest_pixel_format(HDC dc, int fullscreen)
{
    if (!(g_pixel_format_guard & 1)) {
        g_pixel_format_guard |= 1;
        g_pixel_format.dwFlags = (!fullscreen) << 2 | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        g_pixel_format.iPixelType = PFD_TYPE_RGBA;
        g_pixel_format.cColorBits = 24;
        g_pixel_format.cRedBits = 8;
        g_pixel_format.cRedShift = 0;
        g_pixel_format.cGreenBits = 8;
        g_pixel_format.cGreenShift = 8;
        g_pixel_format.cBlueBits = 8;
        g_pixel_format.cBlueShift = 16;
        g_pixel_format.cAlphaBits = 0;
        g_pixel_format.cAlphaShift = 0;
        g_pixel_format.cAccumBits = 0;
        g_pixel_format.cAccumRedBits = 0;
        g_pixel_format.cAccumGreenBits = 0;
        g_pixel_format.cAccumBlueBits = 0;
        g_pixel_format.cAccumAlphaBits = 0;
        g_pixel_format.cDepthBits = 16;
        g_pixel_format.cStencilBits = 0;
        g_pixel_format.cAuxBuffers = 0;
        g_pixel_format.iLayerType = PFD_MAIN_PLANE;
        g_pixel_format.bReserved = 0;
        g_pixel_format.dwLayerMask = 0;
        g_pixel_format.dwVisibleMask = 0;
        g_pixel_format.dwDamageMask = 0;
    }
    int count = g_wglDescribePixelFormat(dc, 1, sizeof(PIXELFORMATDESCRIPTOR), &g_last_pixel_format);
    for (int i = 2; i < count; i++)
        g_wglDescribePixelFormat(dc, i, sizeof(PIXELFORMATDESCRIPTOR), &g_last_pixel_format);
    memset(&g_pixel_format, 0, sizeof(g_pixel_format));
    g_pixel_format.nSize = sizeof(g_pixel_format);
    g_pixel_format.dwFlags = (fullscreen ? 0 : PFD_DRAW_TO_WINDOW) | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    g_pixel_format.cDepthBits = 16;
    g_pixel_format.cColorBits = 16;
    int format = g_wglChoosePixelFormat(dc, &g_pixel_format);
    if (!format)
        return FALSE;
    return SetPixelFormat(dc, format, &g_pixel_format) != 0;
}

extern "C" const char g_dotted_numbers_format[];  // two numbers with a dot between

// The functions the table gets that come after its start, and two that
// other backends share: FUN_00557310 returns 0 and FUN_006ccd70 does nothing
extern "C" int __stdcall opengl_project_near_lights(const MeshNode *node);
extern "C" int __stdcall opengl_project_one_colour(const MeshNode *node, const Colour *color, float unused);
extern "C" int __stdcall opengl_project_sun_alone(const MeshNode *node);
extern "C" int __stdcall opengl_project_near_lights_sse(const MeshNode *node);
extern "C" void __stdcall opengl_map_texture_from_above(const MeshNode *node, float u, float u_scale, float v,
                                                        float v_scale);
extern "C" void __stdcall opengl_set_texture_filter(int linear, int levels);
extern "C" void __stdcall opengl_dither(int on);
extern "C" int __stdcall opengl_put_film_frame(const TextureImage *texture, const DWORD *pixels);
extern "C" void __stdcall opengl_set_fog_colour(const Colour *color);
extern "C" void __stdcall opengl_set_fog(int on);
extern "C" void __stdcall opengl_draw_terrain(int a, int arrows, int terrains, int resources);
extern "C" void __stdcall opengl_read_screen(int left, int top, int right, int bottom, DWORD *pixels);
extern "C" void __stdcall opengl_set_depth_part(float near_z, float far_z);
extern "C" void __stdcall opengl_set_gamma(float red, float green, float blue);
extern "C" void __stdcall opengl_lay_texture_on_cells(int x1, int y1, int x2, int y2, float x, float y,
                                                      int angle,
                                                      float left, float top, float right, float bottom);
extern "C" void __stdcall opengl_draw_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
                                                       int angle,
                                                       float left, float top, float right, float bottom,
                                                       const Colour *color, int fogged);
extern "C" void __stdcall opengl_draw_lit_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
                                                           int angle,
                                                           float left, float top, float right, float bottom,
                                                           float alpha, int fogged);
extern "C" int __stdcall FUN_00557310();
#ifdef PORT
static void start_fog();
extern "C" int __stdcall can_draw_fog();
#endif
extern "C" void __stdcall FUN_006ccd70(TextureImage *texture);

extern "C" int __stdcall start_opengl(const char *library, HWND window, int fullscreen, unsigned width,
                                      unsigned height, int bits, int format)
{
    if (LoadOpenGL(library)) {
        g_opengl_window = window;
        g_next_texture_name = 1;
        if (fullscreen) {
            if (!set_display_mode(width, height, bits, 8))
                return 0;
            if (!show_full_screen())
                return 0;
        } else {
            ShowWindow(window, SW_SHOWNORMAL);
            if (!size_window_called(width, height))
                return 0;
        }
        g_window_dc = GetDC(window);
        if (format >= 0) {
            PIXELFORMATDESCRIPTOR description;
            memset(&description, 0, sizeof(description));
            description.nSize = sizeof(description);
            if (!g_wglDescribePixelFormat(g_window_dc, format, sizeof(description), &description))
                return 0;
            if (!SetPixelFormat(g_window_dc, format, &description))
                return 0;
        } else if (!set_closest_pixel_format(g_window_dc, fullscreen))
            return 0;
        g_gl_context = g_wglCreateContext(g_window_dc);
        if (g_gl_context) {
            g_can_set_gamma = 0;
            if (g_wglMakeCurrent(g_window_dc, g_gl_context)) {
                float half = (float)(width >> 1);
                g_half_screen_width = half;
                g_projection_scale_y = half;
                DAT_009fe1f0 = half;
                g_half_screen_height = (float)(height >> 1);
                g_colour_scale = 1;
                g_texture_scale = 1;
                g_is_glide = 0;
                g_inverse_half_screen_width = 1 / half;
                g_glEnable(GL_DEPTH_TEST);
                g_glDepthFunc(GL_LEQUAL);
                g_glShadeModel(GL_SMOOTH);
                g_glEnable(GL_COLOR_MATERIAL);
                g_glMatrixMode(GL_PROJECTION);
                g_glLoadIdentity();
                // A pixel a unit, y up from the bottom
#ifdef PORT
                g_glOrtho(-PIXEL_MIDDLE, width - PIXEL_MIDDLE, PIXEL_MIDDLE, height + PIXEL_MIDDLE, 0, -1);
#else
                g_glOrtho(0, width, 0, height, 0, -1);
#endif
                g_glMatrixMode(GL_MODELVIEW);
                g_glLoadIdentity();
                g_glEnable(GL_DITHER);
                g_renderer_running = 1;
                // It means sscanf, but reads the version from the standard
                // input, which the game hasn't got: width and height stay as
                // they are, so the version is never 1.0 and opengl_upload_unnamed_texture
                // never used
                const GLubyte *version = g_glGetString(GL_VERSION);
                scanf(g_dotted_numbers_format, version, &width, &height);
                g_opengl_version = (width << 16) + height;
                g_glGetString(GL_EXTENSIONS);
                g_begin_frame = opengl_begin_frame;
                g_end_frame = opengl_end_frame;
                g_draw_faces = opengl_draw_faces;
                g_set_textured = opengl_set_textured;
                g_take_texture = opengl_take_texture;
                g_upload_texture = opengl_upload_texture;
                g_release_texture = opengl_release_texture;
                g_draw_opaque_fogged_triangle = opengl_draw_opaque_triangle;
                g_draw_fogged_triangle = opengl_draw_fogged_triangle;
                g_draw_alpha_triangle = opengl_draw_alpha_triangle;
                g_draw_facing_fogged_triangle = opengl_draw_facing_fogged_triangle;
                g_draw_tinted_triangle = opengl_draw_tinted_triangle;
                g_draw_coloured_triangle = opengl_draw_coloured_triangle;
                g_draw_facing_tinted_triangle = opengl_draw_facing_tinted_triangle;
                g_project_near_lights = opengl_project_near_lights;
                g_project_one_colour = opengl_project_one_colour;
                g_project_near_lights_sse = opengl_project_near_lights_sse;
                g_project_sun_alone = opengl_project_sun_alone;
                g_mouse_on_faces = opengl_mouse_on_faces;
                g_blend_adding = opengl_blend_adding;
                g_blend_off = opengl_blend_off;
                g_blend_alpha = opengl_blend_alpha;
                g_set_texture_repeat = opengl_set_texture_repeat;
                g_write_depth = opengl_write_depth;
                g_test_depth = opengl_test_depth;
                g_map_texture_from_above = opengl_map_texture_from_above;
                g_set_texture_filter = opengl_set_texture_filter;
                g_dither = opengl_dither;
                g_put_film_frame = opengl_put_film_frame;
                g_draw_kept_faces = opengl_draw_kept_faces;
                g_draw_rectangle = opengl_draw_rectangle;
                g_set_fog_colour = opengl_set_fog_colour;
                g_set_fog = opengl_set_fog;
                g_draw_terrain = opengl_draw_terrain;
                g_read_screen = opengl_read_screen;
                g_set_depth_part = opengl_set_depth_part;
#ifdef PORT
                start_fog();
                g_can_draw_two_textures = can_draw_fog;
#else
                g_can_draw_two_textures = FUN_00557310;
#endif
                g_set_gamma = opengl_set_gamma;
                g_lay_texture_on_cells = opengl_lay_texture_on_cells;
                g_draw_ground_rectangle = opengl_draw_ground_rectangle;
                g_draw_lit_ground_rectangle = opengl_draw_lit_ground_rectangle;
                if (g_opengl_version < 0x10001) {
                    g_upload_texture = opengl_upload_unnamed_texture;
                    g_release_texture = FUN_006ccd70;
                }
                return 1;
            }
            g_renderer_running = 0;
        }
    }
    return 0;
}

extern "C" int __stdcall start_opengl_device(const OpenGlDevice *device, HWND window)
{
    move_window_called(0, 0);
    if (device->monitor) {
        int monitor = monitor_index(device->monitor);
        if (monitor >= 0)
            move_window_called(g_monitors.elements[monitor].work_area.left,
                               g_monitors.elements[monitor].work_area.top);
    }
    int started = start_opengl(device->library_name.buffer->text, window, device->is_whole_screen,
                               device->mode->width, device->mode->height,
                               device->mode->pixel_bits,
                               device->pixel_formats[(device->mode->pixel_bits - 16) / 8]);
    if (!started) {
        stop();
        release_direct3d();
        show_in_window();
    }
    return started;
}

extern "C" void __stdcall opengl_map_texture_from_above(const MeshNode *node, float u, float u_scale, float v,
                                                        float v_scale)
{
    float uo = u, uso = u_scale, vo = v, vso = v_scale;
    float su = uso * g_texture_scale;
    float sv = vso * g_texture_scale;
    float ou = uo * g_texture_scale;
    float ov = vo * g_texture_scale;
    for (int i = 0; i < (int)node->vertices; i++) {
        g_drawn_vertices.elements[i].texture_coordinates[0] = node->elements[i >> 2].x(i & 3) * su + ou;
        g_drawn_vertices.elements[i].texture_coordinates[1] = node->elements[i >> 2].y(i & 3) * sv + ov;
    }
}

extern "C" void __stdcall opengl_set_texture_filter(int linear, int levels)
{
#ifdef PORT
    if (!original_pixels()) {
        set_filter(linear ? GL_LINEAR : GL_NEAREST, GL_LINEAR);
        return;
    }
#endif
    if (linear) {
        if (levels)
            g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
        else
            g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        g_glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else
        set_filter(GL_NEAREST, GL_NEAREST);
}

extern "C" void __stdcall opengl_dither(int on)
{
    if (on)
        g_glEnable(GL_DITHER);
    else
        g_glDisable(GL_DITHER);
}

extern "C" int __stdcall opengl_put_film_frame(const TextureImage *texture, const DWORD *pixels)
{
    DWORD *to = (DWORD *)allocate_cleared(texture->width * texture->height * 4);
    DWORD *rgba = to;
    for (int i = 0; i < 256 * 192; i++) {
        DWORD pixel = *pixels++;
        *to++ = (pixel >> 16 & 0xff) | (pixel & 0xff) << 16 | (pixel & 0xff00ff00);
    }
    g_glTexImage2D(GL_TEXTURE_2D, 0, 4, texture->width, texture->height, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, rgba);
    deallocate(rgba);
    return 1;
}

extern "C" void __stdcall opengl_set_fog_colour(const Colour *color)
{
    float rgba[4];
    rgba[0] = color->red();
    rgba[1] = color->green();
    rgba[2] = color->blue();
    rgba[3] = 0;
    g_glFogfv(GL_FOG_COLOR, rgba);
}

// The original's fog isn't drawn, whatever it's asked
extern "C" void __stdcall opengl_set_fog(int on)
{
#ifdef PORT
    if (on && g_fog_coordinate != without_fog) {
        g_glEnable(GL_FOG);
        return;
    }
#endif
    g_glDisable(GL_FOG);
}

// Up to which row they're swapped with the ones below. The original stops short
// of the last two of an even number, which stay the wrong way round
#ifdef PORT
#define MIDDLE_ROW(top, bottom) ((top + bottom + 1) / 2)
#else
#define MIDDLE_ROW(top, bottom) ((top + bottom) / 2)
#endif

extern "C" void __stdcall opengl_read_screen(int left, int top, int right, int bottom, DWORD *pixels)
{
    g_glFinish();
    int width = right - left + 1;
    int height = bottom - top;
    g_glReadPixels(left, g_device_height - bottom - (1 + ROWS_LOWER), width, height + 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    // OpenGL reads from the bottom up: swap the rows
    for (int y = top; y < MIDDLE_ROW(top, bottom); y++) {
        for (int x = left; x <= right; x++) {
            DWORD *a = pixels + (y - top) * width + (x - left);
            DWORD *b = pixels + (height - (y - top)) * (right - left + 1) + (x - left);
            DWORD pixel = *b;
            *b = *a;
            *a = pixel;
        }
    }
}

#ifdef PORT
// The fog by a coordinate that is how much of a vertex isn't fog, if OpenGL has it
static void start_fog()
{
    g_fog_coordinate = without_fog;
    if (original_pixels())
        return;
    FARPROC function = GetProcAddress(g_hOpenGL, "glFogCoordf");
    if (!function)
        return;
    g_fog_coordinate = (void (APIENTRY *)(GLfloat))function;
    const GLfloat linear = GL_LINEAR, source = GL_FOG_COORDINATE, all = 0.0f, none = NO_FOG;
    g_glFogfv(GL_FOG_MODE, &linear);
    g_glFogfv(GL_FOG_COORDINATE_SOURCE, &source);
    g_glFogfv(GL_FOG_START, &none);
    g_glFogfv(GL_FOG_END, &all);
}

// Whether a vertex's fog can be drawn, for g_can_draw_two_textures
extern "C" int __stdcall can_draw_fog()
{
    return g_fog_coordinate != without_fog;
}
#endif

// The game's console: a line at a row and column
extern "C" void __cdecl print_console_at(int column, int row, const char *format, ...);

// Its formats
extern "C" const char g_gl_vendor_format[];
extern "C" const char g_gl_renderer_format[];
extern "C" const char g_gl_version_format[];
extern "C" const char g_gl_extensions_format[];

// The console command OpenGL.ShowInfo
extern "C" void __cdecl show_opengl_info_command()
{
    print_console_at(0, 15, g_gl_vendor_format, g_glGetString(GL_VENDOR));
    print_console_at(0, 16, g_gl_renderer_format, g_glGetString(GL_RENDERER));
    print_console_at(0, 17, g_gl_version_format, g_glGetString(GL_VERSION));
    print_console_at(0, 18, g_gl_extensions_format, g_glGetString(GL_EXTENSIONS));
}

extern "C" void __stdcall opengl_set_depth_part(float near_z, float far_z)
{
    g_depth_far = far_z;
    g_depth_near = near_z;
    g_depth_scale = (far_z - near_z) * 1;
    g_depth_offset = near_z;
}

__forceinline WORD gamma_level(float level, float gamma)
{
    float value = (float)pow(level, gamma) * 65535.0f;
    if (value < 0.0f)
        value = 0.0f;
    else if (value > 65535.0f)
        value = 65535.0f;
    return (WORD)((int)value & 0xff00);
}

extern "C" void __stdcall opengl_set_gamma(float red, float green, float blue)
{
    WORD ramp[3][256];
    red = 1 / red;
    green = 1 / green;
    blue = 1 / blue;
    for (int i = 0; i < 255; i++) {
        float level = i * (1 / 255.0f);
        ramp[0][i] = gamma_level(level, red);
        ramp[1][i] = gamma_level(level, green);
        ramp[2][i] = gamma_level(level, blue);
    }
    HDC dc = GetDC(g_hMainWindow);
    SetDeviceGammaRamp(dc, ramp);
}

extern "C" const char g_enumeration_key_name[];  // the settings' key
extern "C" const char g_open_gl_name[];  // the backend's value there
extern "C" const char g_opengl32_dll_name[];  // the library
extern "C" const char g_software_name[];  // whether software's are enumerated
extern "C" const char g_hardware_name[];  // and hardware's
extern "C" void __stdcall add_opengl_devices(HWND window, const char *library, const char *prefix);

// The modes a device is given: the width, the height, and whether it's the
// one it draws in at first
struct DisplaySize {
    int width;
    int height;
    int is_first_choice;
};
extern "C" const DisplaySize g_display_sizes[4];

extern "C" const char g_space_text[];   // between a monitor's name and the device's
extern "C" const char g_opengl_hardware_name[];  // the driver's own device's name,
extern "C" const char g_opengl_hardware_format[];  // with a text before it,
extern "C" const char g_opengl_software_name[];  // and Windows' own

// A counted object put in a slot, and what was there given up
template <class T>
static __forceinline void put(T *&slot, T *object)
{
    T *old = slot;
    slot = object;
    if (object)
        object->references++;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

template <class T>
static __forceinline void drop(T *object)
{
    if (object && --object->references == 0)
        object->deleting_destructor(1);
}

// The pixel formats of one kind, for 16, 24 and 32 bits
struct PixelFormatsByDepth {
    int pixel_format[3];                // the format
    int has_format[3];                  // there is one
};

static __forceinline OpenGlDevice *new_device(int monitors, int monitor)
{
    OpenGlDevice *device = (OpenGlDevice *)allocate_cleared(sizeof(OpenGlDevice));
    if (device) {
        device->construct();
        device->library_name.buffer = 0;
        device->library_name.init();
        set_vftable(device, &OpenGlDevice::vftable);
    }
    device->pixel_formats[0] = 0;
    device->pixel_formats[1] = 0;
    device->pixel_formats[2] = 0;
    if (monitors) {
        device->name.assign(g_monitors.elements[monitor].name);
        device->name.append(g_space_text);
        device->monitor = g_monitors.elements[monitor].handle;
    }
    return device;
}

static __forceinline GraphicsMode *new_mode(const DisplaySize *size, int bits)
{
    GraphicsMode *mode = (GraphicsMode *)allocate_cleared(sizeof(GraphicsMode));
    if (mode)
        mode->construct();
    mode->width = size->width;
    mode->height = size->height;
    mode->pixel_bits = bits;
    mode->field_18 = 0;
    return mode;
}

static __forceinline void add_device(OpenGlDevice *device)
{
    int at = g_graphics_devices.count;
    g_graphics_devices.set_size_called(at + 1, -1, 1);
    put(g_graphics_devices.elements[at], (Counted *)device);
    drop(device);
}

// OpenGL's devices on each monitor: the graphics driver's own, and Windows'
// in software, as the settings ask. (Each kind of depth starts the list of
// modes again, so a device keeps those of the last it has.)
extern "C" void __stdcall add_opengl_devices(HWND window, const char *library, const char *prefix)
{
    DWORD disposition;
    SettingsKey key(g_enumeration_key_name, &disposition);
    int software = key.read_or(g_software_name, 0);
    int hardware = key.read_or(g_hardware_name, 1);
    int monitors = 0;
    if (g_monitors.count > 1)
        monitors = 1;
    for (int monitor = 0; monitor < (g_monitors.count < 1 ? 1 : g_monitors.count); monitor++) {
        move_window_called(0, 0);
        if (monitors)
            move_window_called(g_monitors.elements[monitor].work_area.left,
                               g_monitors.elements[monitor].work_area.top);
        if (!LoadOpenGL(library))
            return;
        HDC dc = GetDC(window);
        PIXELFORMATDESCRIPTOR format;
        memset(&format, 0, sizeof(format));
        format.nSize = sizeof(format);
        int count = g_wglDescribePixelFormat(dc, 1, sizeof(format), &format);
        PixelFormatsByDepth windows, driver;
        windows.has_format[0] = windows.has_format[1] = windows.has_format[2] = 0;
        windows.pixel_format[0] = windows.pixel_format[1] = windows.pixel_format[2] = 0;
        driver.has_format[0] = driver.has_format[1] = driver.has_format[2] = 0;
        driver.pixel_format[0] = driver.pixel_format[1] = driver.pixel_format[2] = 0;
        for (int i = 2; i < count || (count == 1 && i == 2); i++) {
            if ((format.dwFlags & PFD_SUPPORT_OPENGL) && format.iPixelType == PFD_TYPE_RGBA
                && !(format.dwFlags & PFD_NEED_SYSTEM_PALETTE) && (format.dwFlags & PFD_DOUBLEBUFFER)
                && format.cDepthBits >= 16) {
                switch (format.cColorBits) {
                case 15:
                case 16:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.has_format[0] = 1;
                        windows.pixel_format[0] = i - 1;
                    } else {
                        driver.has_format[0] = 1;
                        driver.pixel_format[0] = i - 1;
                    }
                    break;
                case 24:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.has_format[1] = 1;
                        windows.pixel_format[1] = i - 1;
                    } else {
                        driver.has_format[1] = 1;
                        driver.pixel_format[1] = i - 1;
                    }
                    break;
                case 32:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.has_format[2] = 1;
                        windows.pixel_format[2] = i - 1;
                    } else {
                        driver.has_format[2] = 1;
                        driver.pixel_format[2] = i - 1;
                    }
                    break;
                }
            }
            if (count > 1)
                g_wglDescribePixelFormat(dc, i, sizeof(format), &format);
        }
        if ((driver.has_format[0] || driver.has_format[1] || driver.has_format[2]) && hardware) {
            OpenGlDevice *device = new_device(monitors, monitor);
            if (prefix) {
                char name[260];
                sprintf(name, g_opengl_hardware_format, prefix);
                device->name.append(name);
            } else
                device->name.append(g_opengl_hardware_name);
            device->backend = 1;
            device->library_name.assign(library);
            for (int bits = 16; bits <= 32; bits += 8) {
                if (driver.has_format[(bits - 16) / 8]) {
                    device->pixel_formats[(bits - 16) / 8] = driver.pixel_format[(bits - 16) / 8];
                    GraphicsMode **next = &device->modes;
                    for (const DisplaySize *size = g_display_sizes; size < g_display_sizes + 4; size++) {
                        GraphicsMode *mode = new_mode(size, bits);
                        put(*next, mode);
                        next = &mode->next;
                        if (size->is_first_choice)
                            put(device->mode, mode);
                        drop(mode);
                    }
                }
            }
            add_device(device);
        }
        if ((windows.has_format[0] || windows.has_format[1] || windows.has_format[2]) && !prefix
            && software) {
            OpenGlDevice *device = new_device(monitors, monitor);
            device->name.append(g_opengl_software_name);
            device->backend = 1;
            device->library_name.assign(library);
            for (int bits = 16; bits <= 32; bits += 8) {
                if (windows.has_format[(bits - 16) / 8]) {
                    device->pixel_formats[(bits - 16) / 8] = windows.pixel_format[(bits - 16) / 8];
                    GraphicsMode **next = &device->modes;
                    for (const DisplaySize *size = g_display_sizes; size < g_display_sizes + 4; size++) {
                        GraphicsMode *mode = new_mode(size, bits);
                        put(*next, mode);
                        next = &mode->next;
                        drop(mode);
                    }
                }
            }
            add_device(device);
        }
        ReleaseDC(window, dc);
        UnloadOpenGL();
    }
}

extern "C" void __stdcall find_opengl_devices(HWND window)
{
    DWORD value;
    SettingsKey key(g_enumeration_key_name, &value);
    DWORD size;
    DWORD type;
    DWORD on;
    size = sizeof(value);
    if (RegQueryValueExA(key.player_key, g_open_gl_name, 0, &type, (BYTE *)&value, &size)
        && RegQueryValueExA(key.machine_key, g_open_gl_name, 0, &type, (BYTE *)&value, &size)) {
        on = 1;
        RegSetValueExA(key.player_key, g_open_gl_name, 0, REG_DWORD, (const BYTE *)&on, sizeof(on));
    } else if (!value)
        return;
    add_opengl_devices(window, g_opengl32_dll_name, 0);
}

// --- the transforms ----------------------------------------------------------

// A matrix: a row is an axis' image, the last the translation
struct AxisMatrix {
    float rows[4][4];
};

extern "C" AxisMatrix g_node_to_map;            // the node's to the map
extern "C" AxisMatrix g_map_to_camera;            // the map's to the camera
extern "C" float g_tile_pixels;                 // pixels at depth 1
extern "C" float g_screen_middle_x;             // the middle of the screen
extern "C" float g_screen_middle_y;
extern "C" int g_texture_clock;                 // the clock the textures move by
#ifdef PORT
extern float moon_texture_part;                 // and how far it's behind (port/runtime/)
#define TEXTURE_STEPS ((g_texture_clock & 0x3f) + moon_texture_part)
#else
#define TEXTURE_STEPS (g_texture_clock & 0x3f)
#endif

// The sun's colour (its direction is g_sun_vector), and the light where it
// doesn't reach
extern "C" float g_sun_colour[3];
extern "C" float g_ambient_light[3];
extern "C" float g_unlit_brightness;            // 1: how bright textures of TEXTURE_IS_UNLIT are

// The cells near a node: how many a row, and the first one's place
extern "C" CellLookArray *g_near_cell_looks;
extern "C" int g_corners_in_row;
extern "C" int g_shown_corners_left;
extern "C" int g_shown_corners_top;

// A vertex on the screen, and whether it's off it: by 200 pixels, or its
// depth outside near to 1. The camera never leans to a side, so x across
// doesn't need z.
#define PROJECT_UP(v, x, y, z, kept_up, KEEP) \
    kept_up up = g_map_to_camera.rows[0][1] * x + g_map_to_camera.rows[1][1] * y \
        + g_map_to_camera.rows[2][1] * z + g_map_to_camera.rows[3][1]; \
    float depth = g_map_to_camera.rows[0][2] * x + g_map_to_camera.rows[1][2] * y \
        + g_map_to_camera.rows[2][2] * z + g_map_to_camera.rows[3][2]; \
    double scale = KEEP(g_tile_pixels / depth); \
    v->screen_point.parts[0] = (g_map_to_camera.rows[0][0] * x + g_map_to_camera.rows[1][0] * y \
        + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x; \
    v->screen_point.parts[1] = scale * up + g_screen_middle_y; \
    v->screen_point.parts[2] = depth * g_depth_scale + g_depth_offset

// The vertex i of a node on the map: x, y, z. z is what the node has first,
// then the map's. kept: double where the original keeps x and y in the FPU,
// float where it stores them; the screen's height and scale likewise.
#define TO_MAP(v, x, y, z, kept) \
    v->screen_point.parts[0] = node->elements[i >> 2].x(i & 3); \
    v->screen_point.parts[1] = node->elements[i >> 2].y(i & 3); \
    double z = node->elements[i >> 2].positions[2][i & 3]; \
    kept x = (kept)ON_MAP(v, 0, z); \
    kept y = (kept)ON_MAP(v, 1, z); \
    z = ON_MAP(v, 2, z)

#define ON_MAP(v, axis, height) \
    (g_node_to_map.rows[0][axis] * v->screen_point.parts[0] \
     + g_node_to_map.rows[1][axis] * v->screen_point.parts[1] \
     + g_node_to_map.rows[2][axis] * height + g_node_to_map.rows[3][axis])

// The sun's light on the vertex i of a node: its normal, turned as the node is
#define SUN(v) \
    ScreenPoint normal, turned;   \
    normal.parts[0] = node->elements[i >> 2].normals[0][i & 3];   \
    normal.parts[1] = node->elements[i >> 2].normals[1][i & 3];   \
    normal.parts[2] = node->elements[i >> 2].normals[2][i & 3];   \
    turned.parts[0] = TURNED(normal, 0);   \
    turned.parts[1] = TURNED(normal, 1);   \
    turned.parts[2] = TURNED(normal, 2);   \
    v->sun_light = turned.parts[0] * g_sun_vector.direction[0] + turned.parts[1] * g_sun_vector.direction[1] \
        + turned.parts[2] * g_sun_vector.direction[2]

#define TURNED(normal, axis) \
    (normal.parts[0] * g_node_to_map.rows[0][axis] + normal.parts[1] * g_node_to_map.rows[1][axis]         \
     + normal.parts[2] * g_node_to_map.rows[2][axis])

#define CLIP(v, near_depth) \
    if (v->screen_point.parts[0] < -200.0f || v->screen_point.parts[1] < -200.0f \
        || g_screen_width_float + 200.0f < v->screen_point.parts[0] \
        || g_screen_height_float + 200.0f < v->screen_point.parts[1] || depth > 1.0f || depth < near_depth) \
        v->is_off_screen = 1; \
    else \
        v->is_off_screen = 0

// A texture whose image moves: by a quarter each 8 ticks, and by a 64th
#define MOVE_U \
    KeptFloat quarters = (g_texture_clock >> 3 & 3) * g_texture_scale * 0.25f; \
    KeptFloat steps = TEXTURE_STEPS * g_texture_scale * 0.015625f

#define TEXTURE(v) \
    { \
        KeptFloat u = node->elements[i >> 2].u[i & 3];   \
        v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
        if (flags & TEXTURE_MOVES_BY_QUARTERS) \
            u += quarters; \
        if (flags & TEXTURE_MOVES) \
            u += steps; \
        v->texture_coordinates[0] = u; \
    }

// The nearest whole number, by the FPU (the original's code has it inline)
__forceinline int nearest(float value)
{
    int whole;
    int *at = &whole;
#ifdef PORT
    *at = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
    return whole;
}

// How much fog there is at a place on the map, from the cells it's between, taken
// as the lights' transform takes their brightness
#ifdef PORT
static float map_fog(float x, float y)
{
    int column = nearest(x - 0.5f);
    int row = nearest(y - 0.5f);
    int at = (row - g_shown_corners_top) * g_corners_in_row - g_shown_corners_left + column;
    if (at >= g_near_cell_looks->count)
        at = g_near_cell_looks->count - 1;
    if (at < 0)
        at = 0;
    const CellLook *cells = g_near_cell_looks->elements;
    float across = x - column, down = y - row;
    switch (cells[at].alike_sides) {
    case 1:
        return (1.0f - down) * cells[at].fog + down * cells[at + g_corners_in_row].fog;
    case 2:
        return (1.0f - across) * cells[at].fog + across * cells[at + 1].fog;
    case 3:
        return cells[at].fog;
    }
    return (1.0f - down) * ((1.0f - across) * cells[at].fog + across * cells[at + 1].fog)
        + down
        * ((1.0f - across) * cells[at + g_corners_in_row].fog + across
           * cells[at + g_corners_in_row + 1].fog);
}
#define SET_FOG(v, amount) (v)->fog = amount
#else
#define SET_FOG(v, amount)
#endif

extern "C" int __stdcall opengl_project_sun_alone(const MeshNode *node)
{
    int count = node->vertices;
    MOVE_U;
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        TO_MAP(v, x, y, z, double);
        PROJECT_UP(v, x, y, z, float, rounded);
        CLIP(v, 0.001f);
        SET_FOG(v, NO_FOG);
        SET_ALPHA(v, g_colour_scale);
        v->map_brightness = g_colour_scale;
    }
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        SUN(v);
        if (v->sun_light < 0.0f)
            v->sun_light = 0;
        BYTE flags = (BYTE)node->texture->texture_flags;
        if (flags & TEXTURE_IS_UNLIT) {
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2]
                = g_colour_scale * g_unlit_brightness;
        } else {
            float red = g_sun_colour[0] * v->sun_light + g_ambient_light[0];
            float green = g_sun_colour[1] * v->sun_light + g_ambient_light[1];
            float blue = g_sun_colour[2] * v->sun_light + g_ambient_light[2];
            if (red > 1.0f)
                red = 1.0f;
            if (green > 1.0f)
                green = 1.0f;
            if (blue > 1.0f)
                blue = 1.0f;
            if (red < 0.0f)
                red = 0.0f;
            if (green < 0.0f)
                green = 0.0f;
            if (blue < 0.0f)
                blue = 0.0f;
            v->colour.parts[0] = g_colour_scale * red;
            v->colour.parts[1] = g_colour_scale * green;
            v->colour.parts[2] = blue * g_colour_scale;
        }
        if ((flags & (TEXTURE_HAS_IMAGES | TEXTURE_IS_EMPTY)) == TEXTURE_HAS_IMAGES)
            TEXTURE(v)
    }
    return 1;
}

extern "C" int __stdcall opengl_project_one_colour(const MeshNode *node, const Colour *color, float fog)
{
    int count = node->vertices;
    MOVE_U;
    // The node's place, which nothing uses
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        TO_MAP(v, x, y, z, float);
        PROJECT_UP(v, x, y, z, double, double);
        column = nearest(x - 0.5f);
        row = nearest(y - 0.5f);
        int at = (row - g_shown_corners_top) * g_corners_in_row - g_shown_corners_left + column;
        if (at >= g_near_cell_looks->count)
            at = g_near_cell_looks->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = g_near_cell_looks->elements;
        switch (cells[at].alike_sides) {
        case 1: {
            KeptFloat part = y - row;
            v->map_brightness = (1.0f - part) * cells[at].brightness + part
                * cells[at + g_corners_in_row].brightness;
            break;
        }
        case 2: {
            KeptFloat part = x - column;
            v->map_brightness = (1.0f - part) * cells[at].brightness + part * cells[at + 1].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->map_brightness = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            float rest = rounded(1.0f - across);
            double less = 1.0f - along;
            float along_kept = rounded(along), across_kept = rounded(across);
            double bright = multiplied(along_kept, rest, cells[at + g_corners_in_row].brightness);
            bright += multiplied(less, across_kept, cells[at + 1].brightness);
            bright += multiplied(less, rest, cells[at].brightness);
            bright += multiplied(along_kept, across_kept, cells[at + g_corners_in_row + 1].brightness);
            v->map_brightness = bright;
            break;
        }
        }
        SET_FOG(v, fog > 0.0f ? fog : map_fog(x, y));
        CLIP(v, 0.0f);
    }
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        v->colour.parts[0] = color->red();
        v->colour.parts[1] = color->green();
        v->colour.parts[2] = color->blue();
        v->colour.parts[3] = color->alpha();
        BYTE flags = (BYTE)node->texture->texture_flags;
        TEXTURE(v)
    }
    return 1;
}

// Under the water: the sun's colour and the light where it doesn't reach
extern "C" float g_underwater_sun_colour[3];
extern "C" float g_underwater_ambient_colour[3];
extern "C" float g_node_light_share;    // 0.5: how much of the map's lights a node takes

template <class Blue>
__forceinline void clamp(float *red, float *green, Blue *blue)
{
    if (*red > 1.0f)
        *red = 1.0f;
    if (*green > 1.0f)
        *green = 1.0f;
    if (*blue > 1.0f)
        *blue = 1.0f;
    if (*red < 0.0f)
        *red = 0.0f;
    if (*green < 0.0f)
        *green = 0.0f;
    if (*blue < 0.0f)
        *blue = 0.0f;
}

#define DIM(v) \
    v->map_light[0] *= g_node_light_share; \
    v->map_light[1] *= g_node_light_share; \
    v->map_light[2] *= g_node_light_share

#define ACROSS(v, k, near_part, far_part, far_at) \
    v->map_light[k] = cells[far_at].light.parts[k] * far_part + cells[at].light.parts[k] * near_part

// The vertices of a node: their places on its texture, and the sun's light on
// them; and their colours, the water that high above the node: below it
// they're darker. (In the two transforms' own code, as the original has them.)
#define PLACE_AND_SUN \
    if (flags & TEXTURE_MOVES_BY_QUARTERS) { \
        float moved = (g_texture_clock >> 3 & 3) * g_texture_scale * 0.25f; \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3] + moved; \
        } \
    } else if (flags & TEXTURE_MOVES) { \
        float moved = TEXTURE_STEPS * g_texture_scale * 0.015625f; \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3] + moved; \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3]; \
        } \
    } \
    for (i = 0; i < count; i++) { \
        ScreenVertex *v = &g_drawn_vertices.elements[i]; \
        WORD same = node->elements[i >> 2].same_normal[i & 3]; \
        if (same == 0xffff) { \
            ScreenPoint normal, turned;   \
            normal.parts[0] = node->elements[i >> 2].normals[0][i & 3];   \
            normal.parts[1] = node->elements[i >> 2].normals[1][i & 3];   \
            normal.parts[2] = node->elements[i >> 2].normals[2][i & 3];   \
            turned.parts[0] = rounded(TURNED(normal, 0));   \
            double across = normal.parts[0] * g_node_to_map.rows[0][1]     \
                + normal.parts[1] * g_node_to_map.rows[1][1];     \
            turned.parts[1] = rounded(across + normal.parts[2] * g_node_to_map.rows[2][1]);       \
            double last = TURNED(normal, 2); \
            double sum = last * g_sun_vector.direction[2] + turned.parts[1] * g_sun_vector.direction[1]; \
            v->sun_light = sum + turned.parts[0] * g_sun_vector.direction[0]; \
            if (v->sun_light < 0.0f) \
                v->sun_light = 0; \
        } else \
            v->sun_light = g_drawn_vertices.elements[same].sun_light; \
    }

#define LIGHT \
    if (flags & TEXTURE_IS_UNLIT) { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            double bright = v->map_brightness; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            if (below > 0.0f) { \
                below = (1.0f - below) * g_unlit_brightness; \
                if (below < 0.0f) \
                    below = 0.0f; \
                bright *= below; \
            } else \
                bright *= g_unlit_brightness; \
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2] = bright;          \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            double bright = v->map_brightness; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            float red, green; \
            double blue, sum; \
            if (below > 0.0f) { \
                sum = ((g_underwater_sun_colour[0] - g_sun_colour[0]) * below + g_sun_colour[0]) * v->sun_light \
                    + (g_underwater_ambient_colour[0] - g_ambient_light[0]) * below; \
                sum += g_ambient_light[0]; \
                red = rounded(sum + v->map_light[0]); \
                sum = ((g_underwater_sun_colour[1] - g_sun_colour[1]) * below + g_sun_colour[1]) * v->sun_light \
                    + (g_underwater_ambient_colour[1] - g_ambient_light[1]) * below; \
                sum += g_ambient_light[1]; \
                green = rounded(sum + v->map_light[1]); \
                blue = ((g_underwater_sun_colour[2] - g_sun_colour[2]) * below + g_sun_colour[2]) * v->sun_light \
                    + (g_underwater_ambient_colour[2] - g_ambient_light[2]) * below; \
                blue += g_ambient_light[2]; \
                blue += v->map_light[2]; \
                clamp(&red, &green, &blue); \
                v->colour.parts[0] = red * bright;    \
                v->colour.parts[1] = green * bright;    \
                v->colour.parts[2] = blue * bright;    \
            } else { \
                sum = g_sun_colour[0] * v->sun_light + g_ambient_light[0];      \
                red = rounded(sum + v->map_light[0]); \
                sum = g_sun_colour[1] * v->sun_light + g_ambient_light[1];      \
                green = rounded(sum + v->map_light[1]); \
                blue = g_sun_colour[2] * v->sun_light + g_ambient_light[2];      \
                blue += v->map_light[2]; \
                clamp(&red, &green, &blue); \
                v->colour.parts[0] = red * bright;    \
                v->colour.parts[1] = green * bright;    \
                v->colour.parts[2] = blue * bright;    \
            } \
        } \
    }

// The transform with the lights near the node: the sun's, the map's, and
// darker where the node goes under the water
extern "C" int __stdcall opengl_project_near_lights(const MeshNode *node)
{
    int count = node->vertices;
    int first = g_corners_in_row * g_shown_corners_top + g_shown_corners_left;
    float left = 10000.0f;
    float right = -10000.0f;
    float top = 10000.0f;
    float bottom = -10000.0f;
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        WORD same = node->elements[i >> 2].same_position[i & 3];
        if (same != 0xffff) {
            *v = g_drawn_vertices.elements[same];
            continue;
        }
        v->screen_point.parts[0] = node->elements[i >> 2].x(i & 3);
        v->screen_point.parts[1] = node->elements[i >> 2].y(i & 3);
        double z = node->elements[i >> 2].positions[2][i & 3];
        float x = rounded(ON_MAP(v, 0, z));
        double up_map = g_node_to_map.rows[0][1] * v->screen_point.parts[0] + g_node_to_map.rows[2][1] * z;
        up_map += g_node_to_map.rows[1][1] * v->screen_point.parts[1];
        float y = rounded(up_map + g_node_to_map.rows[3][1]);
        double d = g_node_to_map.rows[0][2] * v->screen_point.parts[0] + g_node_to_map.rows[2][2] * z;
        d += g_node_to_map.rows[1][2] * v->screen_point.parts[1];
        z = d + g_node_to_map.rows[3][2];
        PROJECT_UP(v, x, y, z, double, double);
        int column = nearest(x - 0.5f);
        int row = nearest(y - 0.5f);
        int at = g_corners_in_row * row - first + column;
        if (at >= g_near_cell_looks->count)
            at = g_near_cell_looks->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = g_near_cell_looks->elements;
        switch (cells[at].alike_sides) {
        case 1: {
            double part = y - row;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + g_corners_in_row);
            ACROSS(v, 1, rest, part, at + g_corners_in_row);
            ACROSS(v, 2, rest, part, at + g_corners_in_row);
            DIM(v);
            v->map_brightness = part * g_near_cell_looks->elements[at + g_corners_in_row].brightness
                + rest * g_near_cell_looks->elements[at].brightness;
            break;
        }
        case 2: {
            double part = x - column;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + 1);
            ACROSS(v, 1, rest, part, at + 1);
            ACROSS(v, 2, rest, part, at + 1);
            DIM(v);
            v->map_brightness = part * g_near_cell_looks->elements[at + 1].brightness
                + rest * g_near_cell_looks->elements[at].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->map_light[0] = cell.light.parts[0];
            v->map_light[1] = cell.light.parts[1];
            v->map_light[2] = cell.light.parts[2];
            DIM(v);
            v->map_brightness = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            const CellLook *b = &cells[at + 1];
            const CellLook *c = &cells[at + g_corners_in_row];
            const CellLook *d = &cells[at + g_corners_in_row + 1];
            float rest = rounded(1.0f - across);
            double part[4];
            float along_kept = rounded(along), across_kept = rounded(across);
            part[3] = along_kept * (double)across_kept;
            part[1] = across_kept * (1.0f - along);
            part[2] = along_kept * (double)rest;
            part[0] = rest * (1.0f - along);
            double sum = b->light.parts[0] * part[1] + cells[at].light.parts[0] * part[0];
            sum += d->light.parts[0] * part[3];
            v->map_light[0] = sum + c->light.parts[0] * part[2];
            sum = cells[at].light.parts[1] * part[0] + c->light.parts[1] * part[2];
            sum += d->light.parts[1] * part[3];
            v->map_light[1] = sum + b->light.parts[1] * part[1];
            sum = c->light.parts[2] * part[2] + cells[at].light.parts[2] * part[0];
            sum += d->light.parts[2] * part[3];
            v->map_light[2] = sum + b->light.parts[2] * part[1];
            DIM(v);
            cells = g_near_cell_looks->elements;
            sum = part[2] * cells[at + g_corners_in_row].brightness + part[3] * cells[at + g_corners_in_row + 1].brightness;
            sum += part[0] * cells[at].brightness;
            v->map_brightness = sum + part[1] * cells[at + 1].brightness;
            break;
        }
        }
        SET_FOG(v, map_fog(x, y));
        SET_ALPHA(v, g_colour_scale);
        CLIP(v, 0.001f);
        if (left > v->screen_point.parts[0])
            left = v->screen_point.parts[0];
        else if (right < v->screen_point.parts[0])
            right = v->screen_point.parts[0];
        if (top > v->screen_point.parts[1])
            top = v->screen_point.parts[1];
        else if (bottom < v->screen_point.parts[1])
            bottom = v->screen_point.parts[1];
    }
    BYTE flags = (BYTE)node->texture->texture_flags;
    PLACE_AND_SUN
    // How high the water is above the node
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    float water = STORED((g_water_height[row][column] & 0x1fff) * 0.00390625f - g_node_to_map.rows[3][2]);
    if (g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer)
        water = -100.0f;
    LIGHT
    return left <= g_mouse_screen_x && g_mouse_screen_x <= right && top <= g_mouse_screen_y
        && g_mouse_screen_y <= bottom;
}

// The same for SSE, whatever the backend: two nodes' worths of code, by how
// many vertices there are. Another compiler built it (src/opengl.cpp's own is
// above), which keeps what it computes in the FPU's 53 bits and adds in its
// own order: both are said here, as the last bits are seen. Its places for the
// larger nodes are four at a time, in SSE's single precision, by additions,
// multiplications and one division, all of them exact to the last bit on any
// processor. For those the rest isn't quite the same either: the map's lights
// count whole, nothing is brighter than 255, a vertex as near as 0 is still
// drawn, and there's water in the tunnels.

// A vertex's place in its texture, and how much of the sun is on it
static __forceinline void place_and_sun(const MeshNode *node, int count, int flags)
{
    int i;
    double moved = 0;
    if (flags & TEXTURE_MOVES_BY_QUARTERS)
        moved = (double)(g_texture_scale * 0.25f) * (int)(g_texture_clock >> 3 & 3);
    else if (flags & TEXTURE_MOVES)
#ifdef PORT
        moved = (double)(g_texture_scale * 0.015625f) * TEXTURE_STEPS;
#else
        moved = (double)(g_texture_scale * 0.015625f) * (int)(g_texture_clock & 0x3f);
#endif
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        v->texture_coordinates[1] = four.texture_v[i & 3];
        if (flags & (TEXTURE_MOVES_BY_QUARTERS | TEXTURE_MOVES))
            v->texture_coordinates[0] = rounded(four.u[i & 3] + moved);
        else
            v->texture_coordinates[0] = four.u[i & 3];
    }
    const AxisMatrix &to = g_node_to_map;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.same_normal[i & 3];
        if (same != 0xffff) {
            v->sun_light = g_drawn_vertices.elements[same].sun_light;
            continue;
        }
        double x = four.normals[0][i & 3], y = four.normals[1][i & 3], z = four.normals[2][i & 3];
        double first = added(z * to.rows[2][0], y * to.rows[1][0], x * to.rows[0][0]);
        double second = added(z * to.rows[2][1], y * to.rows[1][1], x * to.rows[0][1]);
        double third = added(z * to.rows[2][2], y * to.rows[1][2], x * to.rows[0][2]);
        double sun = added(second * g_sun_vector.direction[1], third * g_sun_vector.direction[2],
                           first * g_sun_vector.direction[0]);
        v->sun_light = sun < 0.0f ? 0.0f : rounded(sun);
    }
}

// One of a vertex's colours, so deep under the water, or above it: with the
// larger nodes' red the last two are added the other way round
static __forceinline float lit(const ScreenVertex *v, int k, double below, int last_first)
{
    double sum;
    if (below > 0.0f) {
        double more = ((double)g_underwater_ambient_colour[k] - g_ambient_light[k]) * below;
        sum = (double)g_underwater_sun_colour[k] - g_sun_colour[k];
        sum *= below;
        sum += g_sun_colour[k];
        sum *= v->sun_light;
        sum += v->map_light[k];
        if (last_first) {
            sum += more;
            sum += g_ambient_light[k];
        } else {
            sum += g_ambient_light[k];
            sum += more;
        }
    } else {
        sum = (double)v->sun_light * g_sun_colour[k];
        sum += v->map_light[k];
        sum += g_ambient_light[k];
    }
    if (sum > 1.0f)
        sum = 1.0f;
    if (sum < 0.0f)
        sum = 0.0f;
    return rounded(sum * v->map_brightness);
}

static __forceinline void light(const MeshNode *node, int count, int flags, double water,
                                int larger)
{
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        double below = water - node->elements[i >> 2].positions[2][i & 3];
        if (flags & TEXTURE_IS_UNLIT) {
            double bright = g_unlit_brightness;
            if (below > 0.0f) {
                bright = (1.0f - below) * g_unlit_brightness;
                if (bright < 0.0f)
                    bright = 0.0f;
            }
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2] =
                rounded(bright * v->map_brightness);
        } else {
            v->colour.parts[0] = lit(v, 0, below, larger);
            v->colour.parts[1] = lit(v, 1, below, 0);
            v->colour.parts[2] = lit(v, 2, below, 0);
        }
    }
}

// How high the water is above the node
static __forceinline double water_above()
{
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    return (double)(int)(g_water_height[row][column] & 0x1fff) * 0.00390625f - g_node_to_map.rows[3][2];
}

// The map's lights and brightness at a vertex, from the cells it's between:
// dim: only so much of the lights
static __forceinline float weighed(double value, int dim)
{
    float light = rounded(value);
    return dim ? rounded((double)light * g_node_light_share) : light;
}

static __forceinline void between(ScreenVertex *v, const CellLook &near_cell,
                                  const CellLook &far_cell, double part, int dim)
{
    double rest = 1.0f - part;
    for (int k = 0; k < 3; k++)
        v->map_light[k] = weighed(near_cell.light.parts[k] * rest + far_cell.light.parts[k] * part, dim);
    v->map_brightness = rounded(near_cell.brightness * rest + far_cell.brightness * part);
}

static __forceinline void among(ScreenVertex *v, const CellLook *cells, double over, double down)
{
    double part[4];
    part[0] = (1.0f - over) * (1.0f - down);
    part[1] = over * (1.0f - down);
    part[2] = down * (1.0f - over);
    part[3] = over * down;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[g_corners_in_row],
                        &d = cells[g_corners_in_row + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(d.light.parts[k] * part[3], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += a.light.parts[k] * part[0];
        v->map_light[k] = weighed(sum, 1);
    }
    double sum = added(d.brightness * part[3], c.brightness * part[2], b.brightness * part[1]);
    sum += a.brightness * part[0];
    v->map_brightness = rounded(sum);
}

// For the larger nodes
static __forceinline void among_whole(ScreenVertex *v, const CellLook *cells, double over,
                                      double down)
{
    double part[4];
    part[0] = (1.0f - down) * (1.0f - over);
    part[1] = (1.0f - down) * over;
    part[2] = down * (1.0f - over);
    part[3] = down * over;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[g_corners_in_row],
                        &d = cells[g_corners_in_row + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(a.light.parts[k] * part[0], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += d.light.parts[k] * part[3];
        v->map_light[k] = rounded(sum);
    }
    double sum = added(a.brightness * part[0], c.brightness * part[2], b.brightness * part[1]);
    sum += d.brightness * part[3];
    v->map_brightness = rounded(sum);
}

static __forceinline const CellLook *cells_at(int column, int row)
{
    int at = (row - g_shown_corners_top) * g_corners_in_row + (column - g_shown_corners_left);
    if (at >= g_near_cell_looks->count)
        at = g_near_cell_looks->count - 1;
    if (at < 0)
        at = 0;
    return &g_near_cell_looks->elements[at];
}

#define SPREAD(v, x, y, dim, AMONG) \
    int column = nearest(rounded((x) - 0.5f)); \
    int row = nearest(rounded((y) - 0.5f)); \
    const CellLook *cells = cells_at(column, row);      \
    switch (cells->alike_sides) { \
    case 1: \
        between(v, cells[0], cells[g_corners_in_row], (y) - row, dim); \
        break; \
    case 2: \
        between(v, cells[0], cells[1], (x) - column, dim); \
        break; \
    case 3: \
        v->map_light[0] = weighed(cells->light.parts[0], dim);    \
        v->map_light[1] = weighed(cells->light.parts[1], dim);    \
        v->map_light[2] = weighed(cells->light.parts[2], dim);    \
        v->map_brightness = cells->brightness; \
        break; \
    default: \
        AMONG(v, cells, (x) - column, (y) - row); \
        break; \
    }

// What of the screen the node takes, for the mouse
struct Extent {
    __forceinline Extent() : left(10000.0f), right(-10000.0f), top(10000.0f), bottom(-10000.0f)
    {
    }
    __forceinline void add(float x, float y)
    {
        if (left > x)
            left = x;
        else if (right < x)
            right = x;
        if (top > y)
            top = y;
        else if (bottom < y)
            bottom = y;
    }
    __forceinline int mouse() const
    {
        return left <= g_mouse_screen_x && g_mouse_screen_x <= right && top <= g_mouse_screen_y
            && g_mouse_screen_y <= bottom;
    }

    float left, right, top, bottom;
};

extern "C" int __stdcall opengl_project_large_node_sse(int, const MeshNode *node, int, int);

extern "C" int __stdcall opengl_project_near_lights_sse(const MeshNode *node)
{
    int count = node->vertices;
    if (count >= 16)
        return opengl_project_large_node_sse(0, node, 0, 0);
    const AxisMatrix &to = g_node_to_map;
    const AxisMatrix &camera = g_map_to_camera;
    Extent extent;
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.same_position[i & 3];
        if (same != 0xffff) {
            *v = g_drawn_vertices.elements[same];
            continue;
        }
        double across = four.positions[0][i & 3], along = four.positions[1][i & 3];
        double height = four.positions[2][i & 3];
        double x = added(along * to.rows[1][0], across * to.rows[0][0], height * to.rows[2][0]);
        x += to.rows[3][0];
        double y = added(along * to.rows[1][1], across * to.rows[0][1], height * to.rows[2][1]);
        y += to.rows[3][1];
        double z = added(across * to.rows[0][2], along * to.rows[1][2], height * to.rows[2][2]);
        z += to.rows[3][2];
        double depth = added(y * camera.rows[1][2], x * camera.rows[0][2], z * camera.rows[2][2]);
        depth += camera.rows[3][2];
        double scale = g_tile_pixels / depth;
        double right = added(y * camera.rows[1][0], x * camera.rows[0][0], camera.rows[3][0]);
        double up = added(y * camera.rows[1][1], x * camera.rows[0][1], z * camera.rows[2][1]);
        up += camera.rows[3][1];
        v->screen_point.parts[0] = rounded(right * scale + g_screen_middle_x);
        v->screen_point.parts[1] = rounded(scale * up + g_screen_middle_y);
        v->screen_point.parts[2] = rounded(depth * g_depth_scale + g_depth_offset);
        SPREAD(v, x, y, 1, among)
        CLIP(v, 0.001f);
        extent.add(v->screen_point.parts[0], v->screen_point.parts[1]);
    }
    int flags = (BYTE)node->texture->texture_flags;
    place_and_sun(node, count, flags);
    double water = water_above();
    if (g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer)
        water = -100.0f;
    light(node, count, flags, water, 0);
    return extent.mouse();
}

// A row of a matrix's column by a place, as SSE adds it up: each step a float
static __forceinline float column_by(const AxisMatrix &matrix, int axis, float x, float y,
                                     float z)
{
    float across = rounded(rounded((double)matrix.rows[0][axis] * x)
                           + (double)rounded((double)matrix.rows[1][axis] * y));
    float up = rounded(rounded((double)matrix.rows[2][axis] * z)
                       + (double)matrix.rows[3][axis]);
    return rounded((double)across + up);
}

extern "C" int __stdcall opengl_project_large_node_sse(int, const MeshNode *node, int, int)
{
    int count = node->vertices;
    Extent extent;
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        float across = four.positions[0][i & 3], along = four.positions[1][i & 3];
        float height = four.positions[2][i & 3];
        float x = column_by(g_node_to_map, 0, across, along, height);
        float y = column_by(g_node_to_map, 1, across, along, height);
        float z = column_by(g_node_to_map, 2, across, along, height);
        float far_away = column_by(g_map_to_camera, 2, x, y, z);
        float scale = rounded((double)g_tile_pixels / far_away);
        float screen_x = rounded(rounded((double)column_by(g_map_to_camera, 0, x, y, z) * scale)
                                 + (double)g_screen_middle_x);
        float screen_y = rounded(rounded((double)column_by(g_map_to_camera, 1, x, y, z) * scale)
                                 + (double)g_screen_middle_y);
        float depth = rounded((double)far_away * g_depth_scale + g_depth_offset);
        v->screen_point.parts[0] = screen_x;
        v->screen_point.parts[1] = screen_y;
        v->screen_point.parts[2] = depth;
        CLIP(v, 0.0f);
        SPREAD(v, (double)x, (double)y, 0, among_whole)
        if (v->map_brightness > 255.0f)
            v->map_brightness = 255.0f;
        extent.add(screen_x, screen_y);
    }
    int flags = (BYTE)node->texture->texture_flags;
    place_and_sun(node, count, flags);
    light(node, count, flags, water_above(), 1);
    return extent.mouse();
}

// --- the terrain -------------------------------------------------------------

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
#ifdef PORT
    float fog;                          // 255 none, 0 nothing else
#else
    BYTE unknown_1c[4];
#endif
    float texture_coordinates[2];
};

// A corner of the terrain's triangles goes out: to OpenGL, or to the port's own
// renderer while that one draws (port/render/), whose glBegin and glEnd do nothing
#ifdef PORT
void (*moon_take_corner)(const float *place, const float *colour, int has_alpha, float fog,
                         const float *in_texture);
static void send_corner(const CellVertex &v, int faded)
{
    if (moon_take_corner) {
        moon_take_corner(v.screen_point.parts, v.colour.parts, faded, v.fog, v.texture_coordinates);
    } else if (faded) {
        SEND_FADED(v);
    } else {
        SEND(v);
    }
}
#define SEND_CORNER(v) send_corner(v, 0)
#define SEND_FADED_CORNER(v) send_corner(v, 1)
#else
#define SEND_CORNER(v) SEND(v)
#define SEND_FADED_CORNER(v) SEND_FADED(v)
#endif

// A cell's two triangles: its corners are 0, then 1 along x, 2 along y and
// 3 both, cut from 1 to 2 or from 0 to 3
#define CELL_BY(send, cut, corners) \
    if (cut) { \
        g_glBegin(GL_TRIANGLES); \
        send(corners[0]); \
        send(corners[1]); \
        send(corners[2]); \
        send(corners[1]); \
        send(corners[3]); \
        send(corners[2]); \
    } else { \
        g_glBegin(GL_TRIANGLES); \
        send(corners[0]); \
        send(corners[3]); \
        send(corners[2]); \
        send(corners[1]); \
        send(corners[3]); \
        send(corners[0]); \
    } \
    g_glEnd(); \
    g_triangles_asked += 2; \
    g_triangles_drawn += 2
#define CELL(cut, corners) CELL_BY(SEND_CORNER, cut, corners)

extern "C" void __stdcall draw_cell_mark(CellVertex *corners, int x, int y, int cut, int which)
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
__forceinline int arrow(int x, int y, int direction, char layer)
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

extern "C" void __stdcall draw_cell_arrows(CellVertex *corners, int x, int y, int cut, char layer)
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
extern "C" int __stdcall is_nearer_cell_at(float x, float y, float *nearest, float x0, float y0, float z0,
                                           float x1, float y1, float z1, float x2, float y2, float z2,
                                           float x3, float y3, float z3, int glide);
// The image of Terrains.tex for a cell
extern "C" int __stdcall tile_debug_image(int x, int y, int layer);
extern "C" const float g_mip_map_factor;  // 15: what a cell's distance is divided by for its detail
extern "C" Level *g_current_level;          // the current level

// The least and the most of four
#define LEAST(a, b) ((a) < (b) ? (a) : (b))
#define MOST(a, b) ((a) > (b) ? (a) : (b))

// How high a corner is drawn: the ground, or 2 tiles under the water
__forceinline int height_at(int x, int y)
{
    int height = g_ground_height[y][x];
    int water = g_water_height[y][x] & 0x1fff;
    if (height + 0x200 < water)
        height = water - 0x200;
    return height;
}

__forceinline float in_range(float depth)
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
extern "C" void __stdcall opengl_draw_terrain(int a, int arrows, int terrains, int resources)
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
                g_glBegin(GL_TRIANGLES);
                SEND_IN(corners[0], 0.0f, 0.0f, full);
                SEND_IN(corners[1], 0.0f, 0.0f, full);
                SEND_IN(corners[3], 0.0f, 0.0f, full);
                g_glEnd();
                g_glBegin(GL_TRIANGLES);
                SEND_IN(corners[0], 0.0f, full, 0.0f);
                SEND_IN(corners[2], 0.0f, full, 0.0f);
                SEND_IN(corners[3], 0.0f, full, 0.0f);
                g_glEnd();
            } else {
                g_glBegin(GL_TRIANGLES);
                SEND_IN(corners[1], 0.0f, 0.0f, full);
                SEND_IN(corners[2], 0.0f, 0.0f, full);
                SEND_IN(corners[3], 0.0f, 0.0f, full);
                g_glEnd();
                g_glBegin(GL_TRIANGLES);
                SEND_IN(corners[0], 0.0f, full, 0.0f);
                SEND_IN(corners[1], 0.0f, full, 0.0f);
                SEND_IN(corners[2], 0.0f, full, 0.0f);
                g_glEnd();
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
__forceinline void corner(CellVertex *v, int at)
{
    v->screen_point.parts[0] = g_screen_corners[at].x();
    v->screen_point.parts[1] = g_screen_corners[at].y();
    v->screen_point.parts[2] = g_screen_corners[at].z() * g_depth_scale + g_depth_offset;
    SET_FOG(v, g_cell_looks.elements[at].fog);
}

// A cell's corners without the terrain's fog, if they aren't to have it
#ifdef PORT
#define CLEAR_FOG(corners, fogged) \
    for (int k = 0; k < 4 && !(fogged); k++) \
        corners[k].fog = NO_FOG
#else
#define CLEAR_FOG(corners, fogged)
#endif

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

extern "C" void __stdcall opengl_lay_texture_on_cells(int x1, int y1, int x2, int y2, float x, float y,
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

extern "C" void __stdcall opengl_draw_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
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

extern "C" void __stdcall opengl_draw_lit_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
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

OpenGlDevice *OpenGlDevice::own_deleting_destructor(unsigned flags)
{
    library_name.release();
    library_name.buffer = 0;
    set_vftable(this, &GraphicsDevice::vftable);
    if (mode)
        mode->less();
    if (modes)
        modes->less();
    name.release();
    name.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// Whether a point is in a triangle, its corners in the order that faces the
// viewer: under Glide, whose y goes the other way, the other order
static __forceinline int is_in(float x, float y, float ax, float ay, float bx, float by, float cx,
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

extern "C" int __stdcall is_nearer_cell_at(float x, float y, float *nearest, float x0, float y0, float z0,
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
