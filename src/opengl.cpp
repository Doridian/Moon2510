// The OpenGL renderer (0x5f03c0 to 0x5f8c60): the functions it puts in the
// renderer's interface (src/renderer.h) and its start and stop. It draws in
// immediate mode, in pixels, with everything already transformed.
//
// The replay check runs under Direct3D and calls none of it: tools/frames.py
// plays it, and compares its frames with the original's.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "array.h"
#include "game.h"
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
struct Type_005c2750 {
    const char *field_0;
    FARPROC *field_4;
};

extern "C" Type_005c2750 g_OpenGLProcs[355];
extern "C" HMODULE g_hOpenGL;

extern "C" DWORD DAT_009dc56c;          // OpenGL's version, the major in the high word
extern "C" unsigned DAT_009dc568;       // the next texture's name when glGenTextures gives 0
extern "C" HGLRC DAT_009dc574;          // the context
extern "C" HDC DAT_009dc578;            // the window's DC
extern "C" HWND DAT_009dc57c;           // the window
extern "C" float DAT_009dc564;          // 1 / half the width

// The depth range: z * scale + offset
extern "C" float DAT_00750f78;          // the scale
extern "C" float DAT_009dc570;          // the offset

// The mouse on the screen
extern "C" float DAT_009dc7f8;
extern "C" float DAT_009dc7f4;

// Where a pixel lies. The interface is laid out for Direct3D's, whose middles
// are at whole numbers; OpenGL's are half a pixel further, and the original
// draws, and reads the screen, a row lower. At its start the game measures
// what to add to its pictures' edges (FUN_005fef40): nothing by Direct3D, half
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
        *g_OpenGLProcs[i].field_4 = GetProcAddress(g_hOpenGL, g_OpenGLProcs[i].field_0);
    return 1;
}

// The depth range as a frame starts
__forceinline void reset_depth_range()
{
    DAT_009dcfbc = 1;
    DAT_009dcf48 = 0;
    DAT_009dc570 = 0;
    DAT_00750f78 = 1;
}

extern "C" int __stdcall FUN_005f0a20(const Colour *color, int clear)
{
    reset_depth_range();
    g_glClearColor(color->red(), color->green(), color->blue(), color->alpha());
    g_glClearDepth(1);
    if (clear)
        g_glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (DAT_00751238)
        g_glShadeModel(GL_SMOOTH);
    else
        g_glShadeModel(GL_FLAT);
    g_glEnable(GL_TEXTURE_2D);
    g_glEnable(GL_COLOR_MATERIAL);
    return 1;
}

extern "C" int __stdcall FUN_005f0ad0(int show)
{
    g_glFinish();
    if (show)
        return g_wglSwapBuffers(g_wglGetCurrentDC());
    return 1;
}

// The fog. The game works out how much of it each cell in sight has
// (0x617cc0) whatever draws, 255 none and 0 nothing else, and Direct3D takes a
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

// A vertex of DAT_009dcf68's or DAT_009dcf50's
#define SEND(v) \
    FOG((v).fog); \
    g_glTexCoord2fv((v).field_20); \
    g_glColor3f((v).field_c.red(), (v).field_c.green(), (v).field_c.blue()); \
    g_glVertex3fv((v).field_0.parts)
// The same with its colour's alpha, by which explosions, smoke and marks fade
// away under Direct3D. The original's OpenGL draws them in full to their end.
#ifdef PORT
#define SEND_FADED(v) \
    FOG((v).fog); \
    g_glTexCoord2fv((v).field_20); \
    if (original_pixels()) \
        g_glColor3fv((v).field_c.parts); \
    else \
        g_glColor4fv((v).field_c.parts); \
    g_glVertex3fv((v).field_0.parts)
#define SET_ALPHA(v, alpha) (v)->field_c.parts[3] = alpha
#else
#define SEND_FADED(v) SEND(v)
#define SET_ALPHA(v, alpha)
#endif

extern "C" void __stdcall FUN_005f0b00(Texture *texture, const Class_0073afa4 *faces, int mask)
{
    DAT_009dd0ac += faces->count;
    if (!DAT_00751244 && (texture->texture_flags & 0x40))
        return;
    if (texture->texture_flags & 0x80) {
        for (int i = 0; i < faces->count; i++) {
            const Type_00603300 *face = &faces->elements[i];
            if (mask & face->field_6) {
                const Type_005f3510 *b = &DAT_009dcf68.elements[face->field_0[1]];
                const Type_005f3510 *c = &DAT_009dcf68.elements[face->field_0[2]];
                const Type_005f3510 *a = &DAT_009dcf68.elements[face->field_0[0]];
                if ((c->field_0.y() - b->field_0.y()) * (b->field_0.x() - a->field_0.x())
                        >= (b->field_0.y() - a->field_0.y()) * (c->field_0.x() - b->field_0.x())
                    && !a->field_28 && !b->field_28 && !c->field_28) {
                    DAT_009dcf50.elements[DAT_009dcdb8 * 3] = DAT_009dcf68.elements[face->field_0[0]];
                    DAT_009dcf50.elements[DAT_009dcdb8 * 3 + 1] = DAT_009dcf68.elements[face->field_0[1]];
                    DAT_009dcf50.elements[DAT_009dcdb8 * 3 + 2] = DAT_009dcf68.elements[face->field_0[2]];
                    Texture **slot = &DAT_009dcdc0.elements[DAT_009dcdb8].field_0;
                    Texture *old = *slot;
                    *slot = texture;
                    if (texture)
                        texture->references++;
                    if (old)
                        old->release_reference();
                    DAT_009dcdc0.elements[DAT_009dcdb8].field_4 = DAT_009dd094;
                    DAT_009dcdb8++;
                }
            }
        }
    } else {
        texture->use(DAT_009dd094, 0x1000);
        for (int i = 0; i < faces->count; i++) {
            const Type_00603300 *face = &faces->elements[i];
            if (mask & face->field_6) {
                const Type_005f3510 *c = &DAT_009dcf68.elements[face->field_0[2]];
                const Type_005f3510 *b = &DAT_009dcf68.elements[face->field_0[1]];
                const Type_005f3510 *a = &DAT_009dcf68.elements[face->field_0[0]];
                if ((c->field_0.y() - b->field_0.y()) * (b->field_0.x() - a->field_0.x())
                        >= (b->field_0.y() - a->field_0.y()) * (c->field_0.x() - b->field_0.x())
                    && !(a->field_28 | b->field_28 | c->field_28)) {
                    DAT_009dd0b0++;
                    int second = face->field_0[1];
                    int first = face->field_0[0];
                    int third = face->field_0[2];
                    g_glBegin(GL_TRIANGLES);
                    SEND_FADED(DAT_009dcf68.elements[first]);
                    SEND_FADED(DAT_009dcf68.elements[third]);
                    SEND_FADED(DAT_009dcf68.elements[second]);
                    g_glEnd();
                }
            }
        }
    }
}

extern "C" void __stdcall FUN_005f0e70(int on)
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

extern "C" void __stdcall FUN_005f0ea0(const TextureImage *texture)
{
    g_glEnable(GL_TEXTURE_2D);
    g_glBindTexture(GL_TEXTURE_2D, texture->field_30);
    if (DAT_0075123c)
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    if (!(texture->field_4 & 0x70)) {
        g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        g_glDisable(GL_BLEND);
    } else {
        g_glEnable(GL_BLEND);
        g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        g_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}

extern "C" void __stdcall FUN_005f0f70(TextureImage *texture)
{
    g_glDeleteTextures(1, &texture->field_30);
    texture->field_58 = 0;
    texture->field_30 = 0;
}

extern "C" int __stdcall FUN_005f0fa0(TextureImage *texture)
{
    unsigned levels = texture->field_14;
    int size = texture->field_28;
    unsigned width = texture->field_c;
    unsigned height = texture->field_10;
    const DWORD *pixels = texture->field_2c;
    unsigned skip = 0x1000 - texture->field_54;
    for (unsigned i = 0; i != skip; i++) {
        if (width <= 32 || levels <= 1)
            break;
        pixels += height * width;
        size -= height * width;
        width >>= 1;
        height >>= 1;
        levels--;
    }
    int components = 0;
    if (!(texture->field_4 & 0x70))
        components = GL_RGB;
    else if (texture->field_4 & 0x10)
        components = GL_RGBA;
    else if (texture->field_4 & 0x60)
        components = GL_RGBA;
    g_glEnable(GL_TEXTURE_2D);
    texture->field_30 = 0;
    g_glGenTextures(1, &texture->field_30);
    if (texture->field_30 == 0)
        texture->field_30 = DAT_009dc568++;
    if (texture->field_30 > 0)
        g_glBindTexture(GL_TEXTURE_2D, texture->field_30);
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
    if (DAT_0075123c)
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    set_wrap(GL_REPEAT);
    if (texture->field_30 > 0)
        g_glBindTexture(GL_TEXTURE_2D, 0);
    texture->field_58 = texture->field_54;
    return texture->field_30 > 0;
}

// OpenGL 1.0's, without texture names: uploaded each time it's taken
extern "C" int __stdcall FUN_005f1190(TextureImage *texture)
{
    unsigned width = texture->field_c;
    unsigned height = texture->field_10;
    unsigned levels = texture->field_14;
    int size = texture->field_28;
    const DWORD *pixels = texture->field_2c;
    unsigned skip = 0x1000 - texture->field_54;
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
    texture->field_30 = 0;
    for (unsigned level = 0; level < levels; level++) {
        g_glTexImage2D(GL_TEXTURE_2D, level, 4, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        pixels += height * width;
        width >>= 1;
        height >>= 1;
    }
    if (DAT_0075123c)
        set_filter(GL_LINEAR, GL_LINEAR);
    else
        set_filter(GL_NEAREST, GL_NEAREST);
    set_wrap(GL_REPEAT);
    texture->field_58 = 0;
    return 1;
}

// Whether a triangle's vertex can be drawn: not far off the screen, and in
// depth
#define INSIDE(p) \
    ((p)->x() >= -2000 && (p)->x() <= 2000 && (p)->y() >= -2000 && (p)->y() <= 2000 \
     && (p)->z() >= 0 && (p)->z() <= 1)

#define VERTEX(p) g_glVertex3f((p)->x(), (p)->y(), (p)->z() * DAT_00750f78 + DAT_009dc570)

// Whether it doesn't face away
#define FACES(a, b, c) \
    ((b->x() - a->x()) * (c->y() - b->y()) >= (c->x() - b->x()) * (b->y() - a->y()))

extern "C" void __stdcall FUN_005f12e0(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v)
{
    DAT_009dd0ac++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        DAT_009dd0b0++;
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

extern "C" void __stdcall FUN_005f1540(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    DAT_009dd0ac++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        DAT_009dd0b0++;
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

extern "C" void __stdcall FUN_005f17a0(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog, float alpha)
{
    DAT_009dd0ac++;
    if (INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        DAT_009dd0b0++;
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

extern "C" void __stdcall FUN_005f1a40(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog)
{
    DAT_009dd0ac++;
    if (FACES(a, b, c) && INSIDE(a) && INSIDE(b) && INSIDE(c)) {
        DAT_009dd0b0++;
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

extern "C" void __stdcall FUN_005f1cc0(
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

extern "C" void __stdcall FUN_005f1f00(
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

extern "C" void __stdcall FUN_005f2140(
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

extern "C" void __stdcall FUN_005f23b0()
{
    g_glDisable(GL_BLEND);
}

extern "C" void __stdcall FUN_005f23c0()
{
    g_glEnable(GL_BLEND);
    g_glBlendFunc(GL_ONE, GL_ONE);
}

extern "C" void __stdcall FUN_005f23e0()
{
    g_glEnable(GL_BLEND);
    g_glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    g_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

extern "C" void __stdcall FUN_005f2420(int on)
{
    g_glDepthMask(on);
}

extern "C" void __stdcall FUN_005f2440(int test)
{
    g_glDepthFunc(test ? GL_LEQUAL : GL_ALWAYS);
}

extern "C" void __stdcall FUN_005f2460(int repeat)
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

extern "C" int __stdcall FUN_005f3940(const Class_0073afa4 *faces)
{
    int count = faces->count;
    for (int i = 0; i < count; i++) {
        const Type_00603300 *face = &faces->elements[i];
        const Type_005f3510 *a = &DAT_009dcf68.elements[face->field_0[0]];
        if (a->field_28)
            continue;
        const Type_005f3510 *b = &DAT_009dcf68.elements[face->field_0[1]];
        if (b->field_28)
            continue;
        const Type_005f3510 *c = &DAT_009dcf68.elements[face->field_0[2]];
        if (c->field_28)
            continue;
        float ax = a->field_0.x(), ay = a->field_0.y();
        float bx = b->field_0.x(), by = b->field_0.y();
        float cx = c->field_0.x(), cy = c->field_0.y();
        float x = DAT_009dc7f8, y = DAT_009dc7f4;
        if ((cy - by) * (bx - ax) - (by - ay) * (cx - bx) > 0
            && (by - ay) * (ax - x) - (ay - y) * (bx - ax) > 0
            && (cy - by) * (bx - x) - (by - y) * (cx - bx) > 0
            && (ay - cy) * (cx - x) - (cy - y) * (ax - cx) > 0)
            return 1;
    }
    return 0;
}

extern "C" void __stdcall FUN_005f3b20(int unused)
{
    Texture *texture = 0;
    int image = 0;
    BOOL first = TRUE;
    for (int i = 0; i < DAT_009dcdb8; i++) {
        if (!DAT_009dcf50.elements[i * 3].field_28 && !DAT_009dcf50.elements[i * 3 + 1].field_28
            && !DAT_009dcf50.elements[i * 3 + 2].field_28) {
            Type_005fff60 *kept = &DAT_009dcdc0.elements[i];
            if (kept->field_0 != texture || image != kept->field_4 || first) {
                first = FALSE;
                kept->field_0->use(kept->field_4, 0x1000);
            }
            texture = kept->field_0;
            image = kept->field_4;
            DAT_009dd0b0++;
            g_glBegin(GL_TRIANGLES);
            int middle = i * 3 + 1;
            SEND_FADED(DAT_009dcf50.elements[middle - 1]);
            SEND_FADED(DAT_009dcf50.elements[middle + 1]);
            SEND_FADED(DAT_009dcf50.elements[middle]);
            g_glEnd();
        }
    }
}

extern "C" void __stdcall FUN_005f3cd0(float left, float right, float top, float bottom, float u_left,
                                       float u_right, float v_top, float v_bottom, DWORD color, float z)
{
    DAT_009dd0ac += 2;
    DAT_009dd0b0 += 2;
    top = DAT_009dd03c * 2 - top - ROWS_LOWER;
    bottom = DAT_009dd03c * 2 - bottom - ROWS_LOWER;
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

extern "C" void FUN_005c1540();                                 // Direct3D's objects let go of
extern "C" int FUN_0040a810();                                  // the window back in its place
extern "C" int __stdcall FUN_0040a880(int width, int height);   // the window that large inside
extern "C" int FUN_0040a910();                                  // the window over the whole screen
extern "C" void __stdcall FUN_0040b4e0(int x, int y);           // the window moved there
// The screen's mode set
extern "C" int __stdcall FUN_005c21a0(int width, int height, int bits, int a);

// OpenGL let go of
__forceinline void stop()
{
    DAT_009dd09c = 0;
    reset_depth_range();
    g_wglMakeCurrent(0, 0);
    g_wglDeleteContext(DAT_009dc574);
    if (DAT_009dc578)
        ReleaseDC(DAT_009dc57c, DAT_009dc578);
    DAT_009dd120 = 0;
    DAT_009dd124 = 0;
    DAT_009dd128 = 0;
    DAT_009dd130 = 0;
    DAT_009dd134 = 0;
    DAT_009dd138 = 0;
    DAT_009dd13c = 0;
    DAT_009dd15c = 0;
    g_blend_adding = 0;
    g_blend_off = 0;
    g_blend_alpha = 0;
    DAT_009dd064 = 0;
    UnloadOpenGL();
}

extern "C" void __stdcall FUN_005f0960(int window)
{
    stop();
    if (window) {
        FUN_005c1540();
        FUN_0040a810();
    }
}

extern "C" BYTE DAT_009dc558;                       // DAT_00750f80 is filled (bit 0)
extern "C" PIXELFORMATDESCRIPTOR DAT_00750f80;      // the format asked for
extern "C" PIXELFORMATDESCRIPTOR DAT_009dc530;      // the last one the driver has

// What a format the player chose doesn't settle: the closest one the driver
// has to 16 bits of colour and of depth. The walk over all of them keeps
// nothing.
extern "C" BOOL __stdcall FUN_005f03c0(HDC dc, int fullscreen)
{
    if (!(DAT_009dc558 & 1)) {
        DAT_009dc558 |= 1;
        DAT_00750f80.dwFlags = (!fullscreen) << 2 | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        DAT_00750f80.iPixelType = PFD_TYPE_RGBA;
        DAT_00750f80.cColorBits = 24;
        DAT_00750f80.cRedBits = 8;
        DAT_00750f80.cRedShift = 0;
        DAT_00750f80.cGreenBits = 8;
        DAT_00750f80.cGreenShift = 8;
        DAT_00750f80.cBlueBits = 8;
        DAT_00750f80.cBlueShift = 16;
        DAT_00750f80.cAlphaBits = 0;
        DAT_00750f80.cAlphaShift = 0;
        DAT_00750f80.cAccumBits = 0;
        DAT_00750f80.cAccumRedBits = 0;
        DAT_00750f80.cAccumGreenBits = 0;
        DAT_00750f80.cAccumBlueBits = 0;
        DAT_00750f80.cAccumAlphaBits = 0;
        DAT_00750f80.cDepthBits = 16;
        DAT_00750f80.cStencilBits = 0;
        DAT_00750f80.cAuxBuffers = 0;
        DAT_00750f80.iLayerType = PFD_MAIN_PLANE;
        DAT_00750f80.bReserved = 0;
        DAT_00750f80.dwLayerMask = 0;
        DAT_00750f80.dwVisibleMask = 0;
        DAT_00750f80.dwDamageMask = 0;
    }
    int count = g_wglDescribePixelFormat(dc, 1, sizeof(PIXELFORMATDESCRIPTOR), &DAT_009dc530);
    for (int i = 2; i < count; i++)
        g_wglDescribePixelFormat(dc, i, sizeof(PIXELFORMATDESCRIPTOR), &DAT_009dc530);
    memset(&DAT_00750f80, 0, sizeof(DAT_00750f80));
    DAT_00750f80.nSize = sizeof(DAT_00750f80);
    DAT_00750f80.dwFlags = (fullscreen ? 0 : PFD_DRAW_TO_WINDOW) | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    DAT_00750f80.cDepthBits = 16;
    DAT_00750f80.cColorBits = 16;
    int format = g_wglChoosePixelFormat(dc, &DAT_00750f80);
    if (!format)
        return FALSE;
    return SetPixelFormat(dc, format, &DAT_00750f80) != 0;
}

extern "C" const char DAT_00750fe8[];   // two numbers with a dot between

// The functions the table gets that come after its start, and two that
// other backends share: FUN_0049bd90 returns 0 and FUN_00547ac0 does nothing
extern "C" int __stdcall FUN_005f24d0(const MeshNode *node);
extern "C" int __stdcall FUN_005f30e0(const MeshNode *node, const Colour *color, float unused);
extern "C" int __stdcall FUN_005f3510(const MeshNode *node);
extern "C" int __stdcall FUN_00621cd0(const MeshNode *node);
extern "C" void __stdcall FUN_005f4e90(const MeshNode *node, float u, float u_scale, float v,
                                       float v_scale);
extern "C" void __stdcall FUN_005f4f30(int linear, int levels);
extern "C" void __stdcall FUN_005f4fb0(int on);
extern "C" int __stdcall FUN_005f4fe0(const TextureImage *texture, const DWORD *pixels);
extern "C" void __stdcall FUN_005f5080(const Colour *color);
extern "C" void __stdcall FUN_005f50c0(int on);
extern "C" void __stdcall FUN_005f50d0(int a, int arrows, int terrains, int resources);
extern "C" void __stdcall FUN_005f6e30(int left, int top, int right, int bottom, DWORD *pixels);
extern "C" void __stdcall FUN_005f6fa0(float near_z, float far_z);
extern "C" void __stdcall FUN_005f6fd0(float red, float green, float blue);
extern "C" void __stdcall FUN_005f7130(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom);
extern "C" void __stdcall FUN_005f7770(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom,
                                       const Colour *color, int fogged);
extern "C" void __stdcall FUN_005f7de0(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom,
                                       float alpha, int fogged);
extern "C" int __stdcall FUN_0049bd90();
#ifdef PORT
static void start_fog();
extern "C" int __stdcall can_draw_fog();
#endif
extern "C" void __stdcall FUN_00547ac0(TextureImage *texture);

extern "C" int __stdcall FUN_005f0530(const char *library, HWND window, int fullscreen, unsigned width,
                                      unsigned height, int bits, int format)
{
    if (LoadOpenGL(library)) {
        DAT_009dc57c = window;
        DAT_009dc568 = 1;
        if (fullscreen) {
            if (!FUN_005c21a0(width, height, bits, 8))
                return 0;
            if (!FUN_0040a910())
                return 0;
        } else {
            ShowWindow(window, SW_SHOWNORMAL);
            if (!FUN_0040a880(width, height))
                return 0;
        }
        DAT_009dc578 = GetDC(window);
        if (format >= 0) {
            PIXELFORMATDESCRIPTOR description;
            memset(&description, 0, sizeof(description));
            description.nSize = sizeof(description);
            if (!g_wglDescribePixelFormat(DAT_009dc578, format, sizeof(description), &description))
                return 0;
            if (!SetPixelFormat(DAT_009dc578, format, &description))
                return 0;
        } else if (!FUN_005f03c0(DAT_009dc578, fullscreen))
            return 0;
        DAT_009dc574 = g_wglCreateContext(DAT_009dc578);
        if (DAT_009dc574) {
            DAT_009dd0d8 = 0;
            if (g_wglMakeCurrent(DAT_009dc578, DAT_009dc574)) {
                float half = (float)(width >> 1);
                DAT_009dd038 = half;
                DAT_009dd034 = half;
                DAT_009dd040 = half;
                DAT_009dd03c = (float)(height >> 1);
                g_colour_scale = 1;
                g_texture_scale = 1;
                DAT_009dd0c4 = 0;
                DAT_009dc564 = 1 / half;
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
                DAT_009dd09c = 1;
                // It means sscanf, but reads the version from the standard
                // input, which the game hasn't got: width and height stay as
                // they are, so the version is never 1.0 and FUN_005f1190
                // never used
                const GLubyte *version = g_glGetString(GL_VERSION);
                scanf(DAT_00750fe8, version, &width, &height);
                DAT_009dc56c = (width << 16) + height;
                g_glGetString(GL_EXTENSIONS);
                DAT_009dd120 = FUN_005f0a20;
                DAT_009dd124 = FUN_005f0ad0;
                DAT_009dd128 = FUN_005f0b00;
                DAT_009dd130 = FUN_005f0e70;
                DAT_009dd134 = FUN_005f0ea0;
                DAT_009dd138 = FUN_005f0fa0;
                DAT_009dd13c = FUN_005f0f70;
                DAT_009dd15c = FUN_005f12e0;
                DAT_009dd160 = FUN_005f1540;
                DAT_009dd164 = FUN_005f17a0;
                DAT_009dd168 = FUN_005f1a40;
                DAT_009dd16c = FUN_005f1cc0;
                g_draw_coloured_triangle = FUN_005f1f00;
                DAT_009dd174 = FUN_005f2140;
                DAT_009dd180 = FUN_005f24d0;
                DAT_009dd17c = FUN_005f30e0;
                DAT_009dd184 = FUN_00621cd0;
                DAT_009dd188 = FUN_005f3510;
                DAT_009dd12c = FUN_005f3940;
                g_blend_adding = FUN_005f23c0;
                g_blend_off = FUN_005f23b0;
                g_blend_alpha = FUN_005f23e0;
                DAT_009dd118 = FUN_005f2460;
                g_write_depth = FUN_005f2420;
                g_test_depth = FUN_005f2440;
                DAT_009dd18c = FUN_005f4e90;
                DAT_009dd150 = FUN_005f4f30;
                g_dither = FUN_005f4fb0;
                DAT_009dd068 = FUN_005f4fe0;
                DAT_009dd070 = FUN_005f3b20;
                DAT_009dd064 = FUN_005f3cd0;
                g_set_fog_colour = FUN_005f5080;
                g_set_fog = FUN_005f50c0;
                DAT_009dd054 = FUN_005f50d0;
                DAT_009dd084 = FUN_005f6e30;
                DAT_009dcfb8 = FUN_005f6fa0;
#ifdef PORT
                start_fog();
                DAT_009dd06c = can_draw_fog;
#else
                DAT_009dd06c = FUN_0049bd90;
#endif
                DAT_009dd074 = FUN_005f6fd0;
                DAT_009dcfb4 = FUN_005f7130;
                g_draw_ground_rectangle = FUN_005f7770;
                g_draw_lit_ground_rectangle = FUN_005f7de0;
                if (DAT_009dc56c < 0x10001) {
                    DAT_009dd138 = FUN_005f1190;
                    DAT_009dd13c = FUN_00547ac0;
                }
                return 1;
            }
            DAT_009dd09c = 0;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_005f4d50(const Class_0073aec0 *device, HWND window)
{
    FUN_0040b4e0(0, 0);
    if (device->field_1c) {
        int monitor = FUN_005ffd30(device->field_1c);
        if (monitor >= 0)
            FUN_0040b4e0(DAT_009dcf98.elements[monitor].field_14.left,
                         DAT_009dcf98.elements[monitor].field_14.top);
    }
    int started = FUN_005f0530(device->field_2c.buffer->text, window, device->field_18,
                               device->field_14->field_c, device->field_14->field_10,
                               device->field_14->field_14,
                               device->field_20[(device->field_14->field_14 - 16) / 8]);
    if (!started) {
        stop();
        FUN_005c1540();
        FUN_0040a810();
    }
    return started;
}

extern "C" void __stdcall FUN_005f4e90(const MeshNode *node, float u, float u_scale, float v,
                                       float v_scale)
{
    float uo = u, uso = u_scale, vo = v, vso = v_scale;
    float su = uso * g_texture_scale;
    float sv = vso * g_texture_scale;
    float ou = uo * g_texture_scale;
    float ov = vo * g_texture_scale;
    for (int i = 0; i < (int)node->field_14; i++) {
        DAT_009dcf68.elements[i].field_20[0] = node->elements[i >> 2].x(i & 3) * su + ou;
        DAT_009dcf68.elements[i].field_20[1] = node->elements[i >> 2].y(i & 3) * sv + ov;
    }
}

extern "C" void __stdcall FUN_005f4f30(int linear, int levels)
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

extern "C" void __stdcall FUN_005f4fb0(int on)
{
    if (on)
        g_glEnable(GL_DITHER);
    else
        g_glDisable(GL_DITHER);
}

extern "C" int __stdcall FUN_005f4fe0(const TextureImage *texture, const DWORD *pixels)
{
    DWORD *to = (DWORD *)allocate_cleared(texture->field_c * texture->field_10 * 4);
    DWORD *rgba = to;
    for (int i = 0; i < 256 * 192; i++) {
        DWORD pixel = *pixels++;
        *to++ = (pixel >> 16 & 0xff) | (pixel & 0xff) << 16 | (pixel & 0xff00ff00);
    }
    g_glTexImage2D(GL_TEXTURE_2D, 0, 4, texture->field_c, texture->field_10, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, rgba);
    deallocate(rgba);
    return 1;
}

extern "C" void __stdcall FUN_005f5080(const Colour *color)
{
    float rgba[4];
    rgba[0] = color->red();
    rgba[1] = color->green();
    rgba[2] = color->blue();
    rgba[3] = 0;
    g_glFogfv(GL_FOG_COLOR, rgba);
}

// The original's fog isn't drawn, whatever it's asked
extern "C" void __stdcall FUN_005f50c0(int on)
{
#ifdef PORT
    if (on && g_fog_coordinate != without_fog) {
        g_glEnable(GL_FOG);
        return;
    }
#endif
    g_glDisable(GL_FOG);
}

extern "C" void __stdcall FUN_005f6e30(int left, int top, int right, int bottom, DWORD *pixels)
{
    g_glFinish();
    int width = right - left + 1;
    int height = bottom - top;
    g_glReadPixels(left, DAT_009dcf3c - bottom - (1 + ROWS_LOWER), width, height + 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    // OpenGL reads from the bottom up: swap the rows
    for (int y = top; y < (top + bottom) / 2; y++) {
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

// Whether a vertex's fog can be drawn, for DAT_009dd06c
extern "C" int __stdcall can_draw_fog()
{
    return g_fog_coordinate != without_fog;
}
#endif

// The game's console: a line at a row and column
extern "C" void __cdecl print_console_at(int column, int row, const char *format, ...);

// Its formats
extern "C" const char DAT_00751078[];
extern "C" const char DAT_00751064[];
extern "C" const char DAT_00751050[];
extern "C" const char DAT_0075103c[];

// The console command OpenGL.ShowInfo
extern "C" void __cdecl FUN_005f6f20()
{
    print_console_at(0, 15, DAT_00751078, g_glGetString(GL_VENDOR));
    print_console_at(0, 16, DAT_00751064, g_glGetString(GL_RENDERER));
    print_console_at(0, 17, DAT_00751050, g_glGetString(GL_VERSION));
    print_console_at(0, 18, DAT_0075103c, g_glGetString(GL_EXTENSIONS));
}

extern "C" void __stdcall FUN_005f6fa0(float near_z, float far_z)
{
    DAT_009dcfbc = far_z;
    DAT_009dcf48 = near_z;
    DAT_00750f78 = (far_z - near_z) * 1;
    DAT_009dc570 = near_z;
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

extern "C" void __stdcall FUN_005f6fd0(float red, float green, float blue)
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

extern "C" const char DAT_00740ef0[];   // the settings' key
extern "C" const char DAT_00751034[];   // the backend's value there
extern "C" const char DAT_00751024[];   // the library
extern "C" const char DAT_0074cc84[];   // whether software's are enumerated
extern "C" const char DAT_0074cc78[];   // and hardware's
extern "C" void __stdcall FUN_005f3e20(HWND window, const char *library, const char *prefix);

// The modes a device is given: the width, the height, and whether it's the
// one it draws in at first
struct Type_00750fa8 {
    int field_0;
    int field_4;
    int field_8;
};
extern "C" const Type_00750fa8 DAT_00750fa8[4];

extern "C" const char DAT_00745534[];   // between a monitor's name and the device's
extern "C" const char DAT_00751000[];   // the driver's own device's name,
extern "C" const char DAT_00751010[];   // with a text before it,
extern "C" const char DAT_00750ff0[];   // and Windows' own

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
struct Type_005f3e20 {
    int field_0[3];                     // the format
    int field_c[3];                     // there is one
};

static __forceinline Class_0073aec0 *new_device(int monitors, int monitor)
{
    Class_0073aec0 *device = (Class_0073aec0 *)allocate_cleared(sizeof(Class_0073aec0));
    if (device) {
        device->construct();
        device->field_2c.buffer = 0;
        device->field_2c.init();
        set_vftable(device, &Class_0073aec0::vftable);
    }
    device->field_20[0] = 0;
    device->field_20[1] = 0;
    device->field_20[2] = 0;
    if (monitors) {
        device->field_8.assign(DAT_009dcf98.elements[monitor].field_28);
        device->field_8.append(DAT_00745534);
        device->field_1c = DAT_009dcf98.elements[monitor].field_0;
    }
    return device;
}

static __forceinline Class_0073ac88 *new_mode(const Type_00750fa8 *size, int bits)
{
    Class_0073ac88 *mode = (Class_0073ac88 *)allocate_cleared(sizeof(Class_0073ac88));
    if (mode)
        mode->construct();
    mode->field_c = size->field_0;
    mode->field_10 = size->field_4;
    mode->field_14 = bits;
    mode->field_18 = 0;
    return mode;
}

static __forceinline void add_device(Class_0073aec0 *device)
{
    int at = DAT_009dcfd0.count;
    DAT_009dcfd0.FUN_0063b4f0(at + 1, -1, 1);
    put(DAT_009dcfd0.elements[at], (Counted *)device);
    drop(device);
}

// OpenGL's devices on each monitor: the graphics driver's own, and Windows'
// in software, as the settings ask. (Each kind of depth starts the list of
// modes again, so a device keeps those of the last it has.)
extern "C" void __stdcall FUN_005f3e20(HWND window, const char *library, const char *prefix)
{
    DWORD disposition;
    Type_005f4bf0 key(DAT_00740ef0, &disposition);
    int software = key.read_or(DAT_0074cc84, 0);
    int hardware = key.read_or(DAT_0074cc78, 1);
    int monitors = 0;
    if (DAT_009dcf98.count > 1)
        monitors = 1;
    for (int monitor = 0; monitor < (DAT_009dcf98.count < 1 ? 1 : DAT_009dcf98.count); monitor++) {
        FUN_0040b4e0(0, 0);
        if (monitors)
            FUN_0040b4e0(DAT_009dcf98.elements[monitor].field_14.left,
                         DAT_009dcf98.elements[monitor].field_14.top);
        if (!LoadOpenGL(library))
            return;
        HDC dc = GetDC(window);
        PIXELFORMATDESCRIPTOR format;
        memset(&format, 0, sizeof(format));
        format.nSize = sizeof(format);
        int count = g_wglDescribePixelFormat(dc, 1, sizeof(format), &format);
        Type_005f3e20 windows, driver;
        windows.field_c[0] = windows.field_c[1] = windows.field_c[2] = 0;
        windows.field_0[0] = windows.field_0[1] = windows.field_0[2] = 0;
        driver.field_c[0] = driver.field_c[1] = driver.field_c[2] = 0;
        driver.field_0[0] = driver.field_0[1] = driver.field_0[2] = 0;
        for (int i = 2; i < count || (count == 1 && i == 2); i++) {
            if ((format.dwFlags & PFD_SUPPORT_OPENGL) && format.iPixelType == PFD_TYPE_RGBA
                && !(format.dwFlags & PFD_NEED_SYSTEM_PALETTE) && (format.dwFlags & PFD_DOUBLEBUFFER)
                && format.cDepthBits >= 16) {
                switch (format.cColorBits) {
                case 15:
                case 16:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.field_c[0] = 1;
                        windows.field_0[0] = i - 1;
                    } else {
                        driver.field_c[0] = 1;
                        driver.field_0[0] = i - 1;
                    }
                    break;
                case 24:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.field_c[1] = 1;
                        windows.field_0[1] = i - 1;
                    } else {
                        driver.field_c[1] = 1;
                        driver.field_0[1] = i - 1;
                    }
                    break;
                case 32:
                    if (!(format.dwFlags & PFD_GENERIC_ACCELERATED) && (format.dwFlags & PFD_GENERIC_FORMAT)) {
                        windows.field_c[2] = 1;
                        windows.field_0[2] = i - 1;
                    } else {
                        driver.field_c[2] = 1;
                        driver.field_0[2] = i - 1;
                    }
                    break;
                }
            }
            if (count > 1)
                g_wglDescribePixelFormat(dc, i, sizeof(format), &format);
        }
        if ((driver.field_c[0] || driver.field_c[1] || driver.field_c[2]) && hardware) {
            Class_0073aec0 *device = new_device(monitors, monitor);
            if (prefix) {
                char name[260];
                sprintf(name, DAT_00751010, prefix);
                device->field_8.append(name);
            } else
                device->field_8.append(DAT_00751000);
            device->field_c = 1;
            device->field_2c.assign(library);
            for (int bits = 16; bits <= 32; bits += 8) {
                if (driver.field_c[(bits - 16) / 8]) {
                    device->field_20[(bits - 16) / 8] = driver.field_0[(bits - 16) / 8];
                    Class_0073ac88 **next = &device->field_10;
                    for (const Type_00750fa8 *size = DAT_00750fa8; size < DAT_00750fa8 + 4; size++) {
                        Class_0073ac88 *mode = new_mode(size, bits);
                        put(*next, mode);
                        next = &mode->field_24;
                        if (size->field_8)
                            put(device->field_14, mode);
                        drop(mode);
                    }
                }
            }
            add_device(device);
        }
        if ((windows.field_c[0] || windows.field_c[1] || windows.field_c[2]) && !prefix && software) {
            Class_0073aec0 *device = new_device(monitors, monitor);
            device->field_8.append(DAT_00750ff0);
            device->field_c = 1;
            device->field_2c.assign(library);
            for (int bits = 16; bits <= 32; bits += 8) {
                if (windows.field_c[(bits - 16) / 8]) {
                    device->field_20[(bits - 16) / 8] = windows.field_0[(bits - 16) / 8];
                    Class_0073ac88 **next = &device->field_10;
                    for (const Type_00750fa8 *size = DAT_00750fa8; size < DAT_00750fa8 + 4; size++) {
                        Class_0073ac88 *mode = new_mode(size, bits);
                        put(*next, mode);
                        next = &mode->field_24;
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

extern "C" void __stdcall FUN_005f4bf0(HWND window)
{
    DWORD value;
    Type_005f4bf0 key(DAT_00740ef0, &value);
    DWORD size;
    DWORD type;
    DWORD on;
    size = sizeof(value);
    if (RegQueryValueExA(key.field_0, DAT_00751034, 0, &type, (BYTE *)&value, &size)
        && RegQueryValueExA(key.field_4, DAT_00751034, 0, &type, (BYTE *)&value, &size)) {
        on = 1;
        RegSetValueExA(key.field_0, DAT_00751034, 0, REG_DWORD, (const BYTE *)&on, sizeof(on));
    } else if (!value)
        return;
    FUN_005f3e20(window, DAT_00751024, 0);
}

// --- the transforms ----------------------------------------------------------

// A matrix: a row is an axis' image, the last the translation
struct Type_005f3510_matrix {
    float rows[4][4];
};

extern "C" Type_005f3510_matrix g_node_to_map;  // the node's to the map
extern "C" Type_005f3510_matrix g_map_to_camera;  // the map's to the camera
extern "C" float g_tile_pixels;                 // pixels at depth 1
extern "C" float g_screen_middle_x;             // the middle of the screen
extern "C" float g_screen_middle_y;
extern "C" int DAT_009dcfe4;                    // the clock the textures move by

// The sun's colour (its direction is g_sun_vector), and the light where it
// doesn't reach
extern "C" float g_light_everywhere[3];
extern "C" float g_ambient_light[3];
extern "C" float g_unlit_brightness;            // 1: how bright textures of flags 0x40 are

// The cells near a node: how many a row, and the first one's place
extern "C" CellLookArray *DAT_009dcf80;
extern "C" int DAT_009dcf7c;
extern "C" int DAT_009dcf90;
extern "C" int DAT_009dcf88;

// A vertex on the screen, and whether it's off it: by 200 pixels, or its
// depth outside near to 1. The camera never leans to a side, so x across
// doesn't need z.
#define PROJECT_UP(v, x, y, z, kept_up, KEEP) \
    kept_up up = g_map_to_camera.rows[0][1] * x + g_map_to_camera.rows[1][1] * y \
        + g_map_to_camera.rows[2][1] * z + g_map_to_camera.rows[3][1]; \
    float depth = g_map_to_camera.rows[0][2] * x + g_map_to_camera.rows[1][2] * y \
        + g_map_to_camera.rows[2][2] * z + g_map_to_camera.rows[3][2]; \
    double scale = KEEP(g_tile_pixels / depth); \
    v->field_0.parts[0] = (g_map_to_camera.rows[0][0] * x + g_map_to_camera.rows[1][0] * y   \
        + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x; \
    v->field_0.parts[1] = scale * up + g_screen_middle_y; \
    v->field_0.parts[2] = depth * DAT_00750f78 + DAT_009dc570

// The vertex i of a node on the map: x, y, z. z is what the node has first,
// then the map's. kept: double where the original keeps x and y in the FPU,
// float where it stores them; the screen's height and scale likewise.
#define TO_MAP(v, x, y, z, kept) \
    v->field_0.parts[0] = node->elements[i >> 2].x(i & 3);  \
    v->field_0.parts[1] = node->elements[i >> 2].y(i & 3);  \
    double z = node->elements[i >> 2].positions[2][i & 3]; \
    kept x = (kept)ON_MAP(v, 0, z); \
    kept y = (kept)ON_MAP(v, 1, z); \
    z = ON_MAP(v, 2, z)

#define ON_MAP(v, axis, height) \
    (g_node_to_map.rows[0][axis] * v->field_0.parts[0]     \
     + g_node_to_map.rows[1][axis] * v->field_0.parts[1]     \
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
    v->field_3c = turned.parts[0] * g_sun_vector.direction[0] + turned.parts[1] * g_sun_vector.direction[1] \
        + turned.parts[2] * g_sun_vector.direction[2]

#define TURNED(normal, axis) \
    (normal.parts[0] * g_node_to_map.rows[0][axis] + normal.parts[1] * g_node_to_map.rows[1][axis]         \
     + normal.parts[2] * g_node_to_map.rows[2][axis])

#define CLIP(v, near_depth) \
    if (v->field_0.parts[0] < -200.0f || v->field_0.parts[1] < -200.0f     \
        || DAT_009dcfc8 + 200.0f < v->field_0.parts[0]   \
        || DAT_009dcfc4 + 200.0f < v->field_0.parts[1] || depth > 1.0f || depth < near_depth)   \
        v->field_28 = 1; \
    else \
        v->field_28 = 0

// A texture whose image moves: by a quarter each 8 ticks, and by a 64th
#define MOVE_U \
    KeptFloat quarters = (DAT_009dcfe4 >> 3 & 3) * g_texture_scale * 0.25f; \
    KeptFloat steps = (DAT_009dcfe4 & 0x3f) * g_texture_scale * 0.015625f

#define TEXTURE(v) \
    { \
        KeptFloat u = node->elements[i >> 2].u[i & 3];   \
        v->field_20[1] = node->elements[i >> 2].field_70[i & 3]; \
        if (flags & 8) \
            u += quarters; \
        if (flags & 0x20) \
            u += steps; \
        v->field_20[0] = u; \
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
    int at = (row - DAT_009dcf88) * DAT_009dcf7c - DAT_009dcf90 + column;
    if (at >= DAT_009dcf80->count)
        at = DAT_009dcf80->count - 1;
    if (at < 0)
        at = 0;
    const CellLook *cells = DAT_009dcf80->elements;
    float across = x - column, down = y - row;
    switch (cells[at].field_10) {
    case 1:
        return (1.0f - down) * cells[at].fog + down * cells[at + DAT_009dcf7c].fog;
    case 2:
        return (1.0f - across) * cells[at].fog + across * cells[at + 1].fog;
    case 3:
        return cells[at].fog;
    }
    return (1.0f - down) * ((1.0f - across) * cells[at].fog + across * cells[at + 1].fog)
        + down * ((1.0f - across) * cells[at + DAT_009dcf7c].fog + across * cells[at + DAT_009dcf7c + 1].fog);
}
#define SET_FOG(v, amount) (v)->fog = amount
#else
#define SET_FOG(v, amount)
#endif

extern "C" int __stdcall FUN_005f3510(const MeshNode *node)
{
    int count = node->field_14;
    MOVE_U;
    int i;
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        TO_MAP(v, x, y, z, double);
        PROJECT_UP(v, x, y, z, float, rounded);
        CLIP(v, 0.001f);
        SET_FOG(v, NO_FOG);
        SET_ALPHA(v, g_colour_scale);
        v->field_38 = g_colour_scale;
    }
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        SUN(v);
        if (v->field_3c < 0.0f)
            v->field_3c = 0;
        BYTE flags = (BYTE)node->field_2c->texture_flags;
        if (flags & 0x40) {
            v->field_c.parts[0] = v->field_c.parts[1] = v->field_c.parts[2]
                = g_colour_scale * g_unlit_brightness;
        } else {
            float red = g_light_everywhere[0] * v->field_3c + g_ambient_light[0];
            float green = g_light_everywhere[1] * v->field_3c + g_ambient_light[1];
            float blue = g_light_everywhere[2] * v->field_3c + g_ambient_light[2];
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
            v->field_c.parts[0] = g_colour_scale * red;
            v->field_c.parts[1] = g_colour_scale * green;
            v->field_c.parts[2] = blue * g_colour_scale;
        }
        if ((flags & 3) == 1)
            TEXTURE(v)
    }
    return 1;
}

extern "C" int __stdcall FUN_005f30e0(const MeshNode *node, const Colour *color, float fog)
{
    int count = node->field_14;
    MOVE_U;
    // The node's place, which nothing uses
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    int i;
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        TO_MAP(v, x, y, z, float);
        PROJECT_UP(v, x, y, z, double, double);
        column = nearest(x - 0.5f);
        row = nearest(y - 0.5f);
        int at = (row - DAT_009dcf88) * DAT_009dcf7c - DAT_009dcf90 + column;
        if (at >= DAT_009dcf80->count)
            at = DAT_009dcf80->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = DAT_009dcf80->elements;
        switch (cells[at].field_10) {
        case 1: {
            KeptFloat part = y - row;
            v->field_38 = (1.0f - part) * cells[at].brightness + part * cells[at + DAT_009dcf7c].brightness;
            break;
        }
        case 2: {
            KeptFloat part = x - column;
            v->field_38 = (1.0f - part) * cells[at].brightness + part * cells[at + 1].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->field_38 = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            float rest = rounded(1.0f - across);
            double less = 1.0f - along;
            float along_kept = rounded(along), across_kept = rounded(across);
            double bright = multiplied(along_kept, rest, cells[at + DAT_009dcf7c].brightness);
            bright += multiplied(less, across_kept, cells[at + 1].brightness);
            bright += multiplied(less, rest, cells[at].brightness);
            bright += multiplied(along_kept, across_kept, cells[at + DAT_009dcf7c + 1].brightness);
            v->field_38 = bright;
            break;
        }
        }
        SET_FOG(v, fog > 0.0f ? fog : map_fog(x, y));
        CLIP(v, 0.0f);
    }
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        v->field_c.parts[0] = color->red();
        v->field_c.parts[1] = color->green();
        v->field_c.parts[2] = color->blue();
        v->field_c.parts[3] = color->alpha();
        BYTE flags = (BYTE)node->field_2c->texture_flags;
        TEXTURE(v)
    }
    return 1;
}

// Under the water: the sun's colour and the light where it doesn't reach
extern "C" float DAT_009dd018[3];
extern "C" float DAT_009dd008[3];
extern "C" float DAT_00751250;          // 0.5: how much of the map's lights a node takes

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
    v->field_2c[0] *= DAT_00751250; \
    v->field_2c[1] *= DAT_00751250; \
    v->field_2c[2] *= DAT_00751250

#define ACROSS(v, k, near_part, far_part, far_at) \
    v->field_2c[k] = cells[far_at].light.parts[k] * far_part + cells[at].light.parts[k] * near_part

// The vertices of a node: their places on its texture, and the sun's light on
// them; and their colours, the water that high above the node: below it
// they're darker. (In the two transforms' own code, as the original has them.)
#define PLACE_AND_SUN \
    if (flags & 8) { \
        float moved = (DAT_009dcfe4 >> 3 & 3) * g_texture_scale * 0.25f; \
        for (i = 0; i < count; i++) { \
            Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
            v->field_20[1] = node->elements[i >> 2].field_70[i & 3]; \
            v->field_20[0] = node->elements[i >> 2].u[i & 3] + moved;       \
        } \
    } else if (flags & 0x20) { \
        float moved = (DAT_009dcfe4 & 0x3f) * g_texture_scale * 0.015625f; \
        for (i = 0; i < count; i++) { \
            Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
            v->field_20[1] = node->elements[i >> 2].field_70[i & 3]; \
            v->field_20[0] = node->elements[i >> 2].u[i & 3] + moved;       \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
            v->field_20[1] = node->elements[i >> 2].field_70[i & 3]; \
            v->field_20[0] = node->elements[i >> 2].u[i & 3];       \
        } \
    } \
    for (i = 0; i < count; i++) { \
        Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
        WORD same = node->elements[i >> 2].field_90[i & 3]; \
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
            v->field_3c = sum + turned.parts[0] * g_sun_vector.direction[0]; \
            if (v->field_3c < 0.0f) \
                v->field_3c = 0; \
        } else \
            v->field_3c = DAT_009dcf68.elements[same].field_3c; \
    }

#define LIGHT \
    if (flags & 0x40) { \
        for (i = 0; i < count; i++) { \
            Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
            double bright = v->field_38; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            if (below > 0.0f) { \
                below = (1.0f - below) * g_unlit_brightness; \
                if (below < 0.0f) \
                    below = 0.0f; \
                bright *= below; \
            } else \
                bright *= g_unlit_brightness; \
            v->field_c.parts[0] = v->field_c.parts[1] = v->field_c.parts[2] = bright;       \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            Type_005f3510 *v = &DAT_009dcf68.elements[i]; \
            double bright = v->field_38; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            float red, green; \
            double blue, sum; \
            if (below > 0.0f) { \
                sum = ((DAT_009dd018[0] - g_light_everywhere[0]) * below + g_light_everywhere[0]) * v->field_3c \
                    + (DAT_009dd008[0] - g_ambient_light[0]) * below; \
                sum += g_ambient_light[0]; \
                red = rounded(sum + v->field_2c[0]); \
                sum = ((DAT_009dd018[1] - g_light_everywhere[1]) * below + g_light_everywhere[1]) * v->field_3c \
                    + (DAT_009dd008[1] - g_ambient_light[1]) * below; \
                sum += g_ambient_light[1]; \
                green = rounded(sum + v->field_2c[1]); \
                blue = ((DAT_009dd018[2] - g_light_everywhere[2]) * below + g_light_everywhere[2]) * v->field_3c \
                    + (DAT_009dd008[2] - g_ambient_light[2]) * below; \
                blue += g_ambient_light[2]; \
                blue += v->field_2c[2]; \
                clamp(&red, &green, &blue); \
                v->field_c.parts[0] = red * bright;   \
                v->field_c.parts[1] = green * bright;   \
                v->field_c.parts[2] = blue * bright;   \
            } else { \
                sum = g_light_everywhere[0] * v->field_3c + g_ambient_light[0]; \
                red = rounded(sum + v->field_2c[0]); \
                sum = g_light_everywhere[1] * v->field_3c + g_ambient_light[1]; \
                green = rounded(sum + v->field_2c[1]); \
                blue = g_light_everywhere[2] * v->field_3c + g_ambient_light[2]; \
                blue += v->field_2c[2]; \
                clamp(&red, &green, &blue); \
                v->field_c.parts[0] = red * bright;   \
                v->field_c.parts[1] = green * bright;   \
                v->field_c.parts[2] = blue * bright;   \
            } \
        } \
    }

// The transform with the lights near the node: the sun's, the map's, and
// darker where the node goes under the water
extern "C" int __stdcall FUN_005f24d0(const MeshNode *node)
{
    int count = node->field_14;
    int first = DAT_009dcf7c * DAT_009dcf88 + DAT_009dcf90;
    float left = 10000.0f;
    float right = -10000.0f;
    float top = 10000.0f;
    float bottom = -10000.0f;
    int i;
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        WORD same = node->elements[i >> 2].field_98[i & 3];
        if (same != 0xffff) {
            *v = DAT_009dcf68.elements[same];
            continue;
        }
        v->field_0.parts[0] = node->elements[i >> 2].x(i & 3);
        v->field_0.parts[1] = node->elements[i >> 2].y(i & 3);
        double z = node->elements[i >> 2].positions[2][i & 3];
        float x = rounded(ON_MAP(v, 0, z));
        double up_map = g_node_to_map.rows[0][1] * v->field_0.parts[0] + g_node_to_map.rows[2][1] * z;
        up_map += g_node_to_map.rows[1][1] * v->field_0.parts[1];
        float y = rounded(up_map + g_node_to_map.rows[3][1]);
        double d = g_node_to_map.rows[0][2] * v->field_0.parts[0] + g_node_to_map.rows[2][2] * z;
        d += g_node_to_map.rows[1][2] * v->field_0.parts[1];
        z = d + g_node_to_map.rows[3][2];
        PROJECT_UP(v, x, y, z, double, double);
        int column = nearest(x - 0.5f);
        int row = nearest(y - 0.5f);
        int at = DAT_009dcf7c * row - first + column;
        if (at >= DAT_009dcf80->count)
            at = DAT_009dcf80->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = DAT_009dcf80->elements;
        switch (cells[at].field_10) {
        case 1: {
            double part = y - row;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + DAT_009dcf7c);
            ACROSS(v, 1, rest, part, at + DAT_009dcf7c);
            ACROSS(v, 2, rest, part, at + DAT_009dcf7c);
            DIM(v);
            v->field_38 = part * DAT_009dcf80->elements[at + DAT_009dcf7c].brightness
                + rest * DAT_009dcf80->elements[at].brightness;
            break;
        }
        case 2: {
            double part = x - column;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + 1);
            ACROSS(v, 1, rest, part, at + 1);
            ACROSS(v, 2, rest, part, at + 1);
            DIM(v);
            v->field_38 = part * DAT_009dcf80->elements[at + 1].brightness
                + rest * DAT_009dcf80->elements[at].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->field_2c[0] = cell.light.parts[0];
            v->field_2c[1] = cell.light.parts[1];
            v->field_2c[2] = cell.light.parts[2];
            DIM(v);
            v->field_38 = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            const CellLook *b = &cells[at + 1];
            const CellLook *c = &cells[at + DAT_009dcf7c];
            const CellLook *d = &cells[at + DAT_009dcf7c + 1];
            float rest = rounded(1.0f - across);
            double part[4];
            float along_kept = rounded(along), across_kept = rounded(across);
            part[3] = along_kept * (double)across_kept;
            part[1] = across_kept * (1.0f - along);
            part[2] = along_kept * (double)rest;
            part[0] = rest * (1.0f - along);
            double sum = b->light.parts[0] * part[1] + cells[at].light.parts[0] * part[0];
            sum += d->light.parts[0] * part[3];
            v->field_2c[0] = sum + c->light.parts[0] * part[2];
            sum = cells[at].light.parts[1] * part[0] + c->light.parts[1] * part[2];
            sum += d->light.parts[1] * part[3];
            v->field_2c[1] = sum + b->light.parts[1] * part[1];
            sum = c->light.parts[2] * part[2] + cells[at].light.parts[2] * part[0];
            sum += d->light.parts[2] * part[3];
            v->field_2c[2] = sum + b->light.parts[2] * part[1];
            DIM(v);
            cells = DAT_009dcf80->elements;
            sum = part[2] * cells[at + DAT_009dcf7c].brightness + part[3] * cells[at + DAT_009dcf7c + 1].brightness;
            sum += part[0] * cells[at].brightness;
            v->field_38 = sum + part[1] * cells[at + 1].brightness;
            break;
        }
        }
        SET_FOG(v, map_fog(x, y));
        SET_ALPHA(v, g_colour_scale);
        CLIP(v, 0.001f);
        if (left > v->field_0.parts[0])
            left = v->field_0.parts[0];
        else if (right < v->field_0.parts[0])
            right = v->field_0.parts[0];
        if (top > v->field_0.parts[1])
            top = v->field_0.parts[1];
        else if (bottom < v->field_0.parts[1])
            bottom = v->field_0.parts[1];
    }
    BYTE flags = (BYTE)node->field_2c->texture_flags;
    PLACE_AND_SUN
    // How high the water is above the node
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    float water = STORED((g_water_height[row][column] & 0x1fff) * 0.00390625f - g_node_to_map.rows[3][2]);
    if (g_camera_records.elements[DAT_009dcd6c[g_view_index].field_30].field_84)
        water = -100.0f;
    LIGHT
    return left <= DAT_009dc7f8 && DAT_009dc7f8 <= right && top <= DAT_009dc7f4
        && DAT_009dc7f4 <= bottom;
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
    if (flags & 8)
        moved = (double)(g_texture_scale * 0.25f) * (int)(DAT_009dcfe4 >> 3 & 3);
    else if (flags & 0x20)
        moved = (double)(g_texture_scale * 0.015625f) * (int)(DAT_009dcfe4 & 0x3f);
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        v->field_20[1] = four.field_70[i & 3];
        if (flags & 0x28)
            v->field_20[0] = rounded(four.u[i & 3] + moved);
        else
            v->field_20[0] = four.u[i & 3];
    }
    const Type_005f3510_matrix &to = g_node_to_map;
    for (i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.field_90[i & 3];
        if (same != 0xffff) {
            v->field_3c = DAT_009dcf68.elements[same].field_3c;
            continue;
        }
        double x = four.normals[0][i & 3], y = four.normals[1][i & 3], z = four.normals[2][i & 3];
        double first = added(z * to.rows[2][0], y * to.rows[1][0], x * to.rows[0][0]);
        double second = added(z * to.rows[2][1], y * to.rows[1][1], x * to.rows[0][1]);
        double third = added(z * to.rows[2][2], y * to.rows[1][2], x * to.rows[0][2]);
        double sun = added(second * g_sun_vector.direction[1], third * g_sun_vector.direction[2],
                           first * g_sun_vector.direction[0]);
        v->field_3c = sun < 0.0f ? 0.0f : rounded(sun);
    }
}

// One of a vertex's colours, so deep under the water, or above it: with the
// larger nodes' red the last two are added the other way round
static __forceinline float lit(const Type_005f3510 *v, int k, double below, int last_first)
{
    double sum;
    if (below > 0.0f) {
        double more = ((double)DAT_009dd008[k] - g_ambient_light[k]) * below;
        sum = (double)DAT_009dd018[k] - g_light_everywhere[k];
        sum *= below;
        sum += g_light_everywhere[k];
        sum *= v->field_3c;
        sum += v->field_2c[k];
        if (last_first) {
            sum += more;
            sum += g_ambient_light[k];
        } else {
            sum += g_ambient_light[k];
            sum += more;
        }
    } else {
        sum = (double)v->field_3c * g_light_everywhere[k];
        sum += v->field_2c[k];
        sum += g_ambient_light[k];
    }
    if (sum > 1.0f)
        sum = 1.0f;
    if (sum < 0.0f)
        sum = 0.0f;
    return rounded(sum * v->field_38);
}

static __forceinline void light(const MeshNode *node, int count, int flags, double water,
                                int larger)
{
    for (int i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        double below = water - node->elements[i >> 2].positions[2][i & 3];
        if (flags & 0x40) {
            double bright = g_unlit_brightness;
            if (below > 0.0f) {
                bright = (1.0f - below) * g_unlit_brightness;
                if (bright < 0.0f)
                    bright = 0.0f;
            }
            v->field_c.parts[0] = v->field_c.parts[1] = v->field_c.parts[2] =
                rounded(bright * v->field_38);
        } else {
            v->field_c.parts[0] = lit(v, 0, below, larger);
            v->field_c.parts[1] = lit(v, 1, below, 0);
            v->field_c.parts[2] = lit(v, 2, below, 0);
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
    return dim ? rounded((double)light * DAT_00751250) : light;
}

static __forceinline void between(Type_005f3510 *v, const CellLook &near_cell,
                                  const CellLook &far_cell, double part, int dim)
{
    double rest = 1.0f - part;
    for (int k = 0; k < 3; k++)
        v->field_2c[k] = weighed(near_cell.light.parts[k] * rest + far_cell.light.parts[k] * part, dim);
    v->field_38 = rounded(near_cell.brightness * rest + far_cell.brightness * part);
}

static __forceinline void among(Type_005f3510 *v, const CellLook *cells, double over, double down)
{
    double part[4];
    part[0] = (1.0f - over) * (1.0f - down);
    part[1] = over * (1.0f - down);
    part[2] = down * (1.0f - over);
    part[3] = over * down;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[DAT_009dcf7c],
                        &d = cells[DAT_009dcf7c + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(d.light.parts[k] * part[3], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += a.light.parts[k] * part[0];
        v->field_2c[k] = weighed(sum, 1);
    }
    double sum = added(d.brightness * part[3], c.brightness * part[2], b.brightness * part[1]);
    sum += a.brightness * part[0];
    v->field_38 = rounded(sum);
}

// For the larger nodes
static __forceinline void among_whole(Type_005f3510 *v, const CellLook *cells, double over,
                                      double down)
{
    double part[4];
    part[0] = (1.0f - down) * (1.0f - over);
    part[1] = (1.0f - down) * over;
    part[2] = down * (1.0f - over);
    part[3] = down * over;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[DAT_009dcf7c],
                        &d = cells[DAT_009dcf7c + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(a.light.parts[k] * part[0], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += d.light.parts[k] * part[3];
        v->field_2c[k] = rounded(sum);
    }
    double sum = added(a.brightness * part[0], c.brightness * part[2], b.brightness * part[1]);
    sum += d.brightness * part[3];
    v->field_38 = rounded(sum);
}

static __forceinline const CellLook *cells_at(int column, int row)
{
    int at = (row - DAT_009dcf88) * DAT_009dcf7c + (column - DAT_009dcf90);
    if (at >= DAT_009dcf80->count)
        at = DAT_009dcf80->count - 1;
    if (at < 0)
        at = 0;
    return &DAT_009dcf80->elements[at];
}

#define SPREAD(v, x, y, dim, AMONG) \
    int column = nearest(rounded((x) - 0.5f)); \
    int row = nearest(rounded((y) - 0.5f)); \
    const CellLook *cells = cells_at(column, row);      \
    switch (cells->field_10) { \
    case 1: \
        between(v, cells[0], cells[DAT_009dcf7c], (y) - row, dim); \
        break; \
    case 2: \
        between(v, cells[0], cells[1], (x) - column, dim); \
        break; \
    case 3: \
        v->field_2c[0] = weighed(cells->light.parts[0], dim);     \
        v->field_2c[1] = weighed(cells->light.parts[1], dim);     \
        v->field_2c[2] = weighed(cells->light.parts[2], dim);     \
        v->field_38 = cells->brightness; \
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
        return left <= DAT_009dc7f8 && DAT_009dc7f8 <= right && top <= DAT_009dc7f4
            && DAT_009dc7f4 <= bottom;
    }

    float left, right, top, bottom;
};

extern "C" int __stdcall FUN_0061d2e0(int, const MeshNode *node, int, int);

extern "C" int __stdcall FUN_00621cd0(const MeshNode *node)
{
    int count = node->field_14;
    if (count >= 16)
        return FUN_0061d2e0(0, node, 0, 0);
    const Type_005f3510_matrix &to = g_node_to_map;
    const Type_005f3510_matrix &camera = g_map_to_camera;
    Extent extent;
    for (int i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.field_98[i & 3];
        if (same != 0xffff) {
            *v = DAT_009dcf68.elements[same];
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
        v->field_0.parts[0] = rounded(right * scale + g_screen_middle_x);
        v->field_0.parts[1] = rounded(scale * up + g_screen_middle_y);
        v->field_0.parts[2] = rounded(depth * DAT_00750f78 + DAT_009dc570);
        SPREAD(v, x, y, 1, among)
        CLIP(v, 0.001f);
        extent.add(v->field_0.parts[0], v->field_0.parts[1]);
    }
    int flags = (BYTE)node->field_2c->texture_flags;
    place_and_sun(node, count, flags);
    double water = water_above();
    if (g_camera_records.elements[DAT_009dcd6c[g_view_index].field_30].field_84)
        water = -100.0f;
    light(node, count, flags, water, 0);
    return extent.mouse();
}

// A row of a matrix's column by a place, as SSE adds it up: each step a float
static __forceinline float column_by(const Type_005f3510_matrix &matrix, int axis, float x, float y,
                                     float z)
{
    float across = rounded(rounded((double)matrix.rows[0][axis] * x)
                           + (double)rounded((double)matrix.rows[1][axis] * y));
    float up = rounded(rounded((double)matrix.rows[2][axis] * z)
                       + (double)matrix.rows[3][axis]);
    return rounded((double)across + up);
}

extern "C" int __stdcall FUN_0061d2e0(int, const MeshNode *node, int, int)
{
    int count = node->field_14;
    Extent extent;
    for (int i = 0; i < count; i++) {
        Type_005f3510 *v = &DAT_009dcf68.elements[i];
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
        float depth = rounded((double)far_away * DAT_00750f78 + DAT_009dc570);
        v->field_0.parts[0] = screen_x;
        v->field_0.parts[1] = screen_y;
        v->field_0.parts[2] = depth;
        CLIP(v, 0.0f);
        SPREAD(v, (double)x, (double)y, 0, among_whole)
        if (v->field_38 > 255.0f)
            v->field_38 = 255.0f;
        extent.add(screen_x, screen_y);
    }
    int flags = (BYTE)node->field_2c->texture_flags;
    place_and_sun(node, count, flags);
    light(node, count, flags, water_above(), 1);
    return extent.mouse();
}

// --- the terrain -------------------------------------------------------------

// What each corner of the cells in sight has, beside src/terrain.h's
struct Type_005f7130_corner {
    float x() const { return field_0[0]; }
    float y() const { return field_0[1]; }
    float z() const { return field_0[2]; }

    float field_0[3];                               // on the screen, the depth before the range
    float field_c;
};
extern "C" Type_005f7130_corner *DAT_00a202c4;
// The map's cells, by row and then column: 0x8000 the cell is cut from its
// other corner
extern "C" DWORD DAT_0091c8b8[256][256];
// The images of what's marked on the terrain (Textures\Symbolic.tex's)
extern "C" int DAT_00a30474[63];

// The first 0x28 bytes of a vertex
struct Type_005f8c60 {
    ScreenPoint field_0;
    Colour field_c;
#ifdef PORT
    float fog;                          // 255 none, 0 nothing else
#else
    BYTE unknown_1c[4];
#endif
    float field_20[2];
};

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
    DAT_009dd0ac += 2; \
    DAT_009dd0b0 += 2
#define CELL(cut, corners) CELL_BY(SEND, cut, corners)

extern "C" void __stdcall FUN_005f8c60(Type_005f8c60 *corners, int x, int y, int cut, int which)
{
    if (which) {
        float high = g_texture_scale * 0.96875f;
        float low = g_texture_scale * 0.03125f;
        int at = (y - g_drawn_top) * g_corner_row - g_drawn_left + x;
        float a = g_cell_looks.elements[at].brightness;
        float b = g_cell_looks.elements[at + 1].brightness;
        float c = g_cell_looks.elements[at + g_corner_row].brightness;
        float d = g_cell_looks.elements[at + g_corner_row + 1].brightness;
        corners[0].field_c.set(a, a, a);
        corners[1].field_c.set(b, b, b);
        corners[2].field_c.set(c, c, c);
        corners[3].field_c.set(d, d, d);
        DAT_00a20368->use(DAT_00a30474[which - 1], 0x1000);
        corners[0].field_20[0] = low;
        corners[0].field_20[1] = low;
        corners[1].field_20[0] = low;
        corners[1].field_20[1] = high;
        corners[2].field_20[0] = high;
        corners[2].field_20[1] = low;
        corners[3].field_20[0] = high;
        corners[3].field_20[1] = high;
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

extern "C" void __stdcall FUN_005f8480(Type_005f8c60 *corners, int x, int y, int cut, char layer)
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
    int at = (y - g_drawn_top) * g_corner_row - g_drawn_left + x;
    float a = g_cell_looks.elements[at].brightness;
    float b = g_cell_looks.elements[at + 1].brightness;
    float c = g_cell_looks.elements[at + g_corner_row].brightness;
    float d = g_cell_looks.elements[at + g_corner_row + 1].brightness;
    corners[0].field_c.set(a, a, a);
    corners[1].field_c.set(b, b, b);
    corners[2].field_c.set(c, c, c);
    corners[3].field_c.set(d, d, d);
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
            DAT_00a2038c->use(image, 0x1000);
            corners[0].field_20[0] = u0[i];
            corners[0].field_20[1] = v0[i];
            corners[1].field_20[0] = u1[i];
            corners[1].field_20[1] = v1[i];
            corners[2].field_20[0] = u2[i];
            corners[2].field_20[1] = v2[i];
            corners[3].field_20[0] = u3[i];
            corners[3].field_20[1] = v3[i];
            CELL(cut, corners);
        }
    }
}

// Whether two of the cells in sight have the same light
extern "C" int __stdcall FUN_005be4d0(const CellLook *a, const CellLook *b);
// Whether a point is in a cell of the terrain on the screen and nearer than
// what was found, which it sets: the corners' x, y and depth
extern "C" int __stdcall FUN_005be520(float x, float y, float *nearest, float x0, float y0, float z0,
                                      float x1, float y1, float z1, float x2, float y2, float z2,
                                      float x3, float y3, float z3, int glide);
// The image of Terrains.tex for a cell
extern "C" int __stdcall FUN_0056c310(int x, int y, int layer);
extern "C" int DAT_00a203f4;            // the corners in sight, all the rows
extern "C" const float DAT_00751908;    // 15: what a cell's field_18 is divided by for its detail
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
    v.field_0.parts[0] = DAT_00a202c4[at].field_0[0];   \
    v.field_0.parts[1] = DAT_00a202c4[at].field_0[1];   \
    v.field_0.parts[2] = DAT_00a202c4[at].field_0[2] * DAT_00750f78 + DAT_009dc570

#define KEPT(v, at, mark) \
    depth = in_range(depth); \
    v.field_0.parts[2] = depth * DAT_00750f78 + DAT_009dc570;   \
    DAT_00a202c4[at].field_0[0] = v.field_0.parts[0];   \
    DAT_00a202c4[at].field_0[1] = v.field_0.parts[1];   \
    DAT_00a202c4[at].field_0[2] = depth; \
    mark |= 0x10

// The corner itself, and the one below it
#define PLACE(v, height) \
    depth = STORED(camera.rows[2][2] * height * 0.00390625f + across.parts[2]);      \
    v.field_0.parts[0] = g_tile_pixels / depth * across.parts[0] + g_screen_middle_x; \
    v.field_0.parts[1] = (camera.rows[2][1] * height * 0.00390625f + across.parts[1])        \
        * (g_tile_pixels / depth) + g_screen_middle_y

#define PLACE_BELOW(v, height) \
    depth = STORED(added(across.parts[2], camera.rows[1][2],      \
                         camera.rows[2][2] * height * 0.00390625f));    \
    v.field_0.parts[0] = (across.parts[0] + camera.rows[1][0]) * (g_tile_pixels / depth)       \
        + g_screen_middle_x; \
    v.field_0.parts[1] = added(camera.rows[2][1] * height * 0.00390625f, camera.rows[1][1],         \
                               across.parts[1])     \
        * (g_tile_pixels / depth) + g_screen_middle_y

#define NEXT_CELL \
    across.parts[0] = STORED(across.parts[0] + camera.rows[0][0]);        \
    across.parts[1] = STORED(across.parts[1] + camera.rows[0][1]);        \
    across.parts[2] = STORED(across.parts[2] + camera.rows[0][2])

// A corner sent in one colour
#define SEND_IN(v, red, green, blue) \
    v.field_c.set(red, green, blue); \
    SEND(v)

// The ground of the cells in sight. First what light each corner gets, and
// which cells have the same at more corners; then the cells.
extern "C" void __stdcall FUN_005f50d0(int a, int arrows, int terrains, int resources)
{
    PlayerPart *part = g_interface->get_part();
    if (!part)
        return;
    if (!g_current_level)
        return;
    DAT_009dd118(0);
    int i = 0;
    unsigned x, y;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, i++) {
            if (g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff)) {
                // Lava lights the ground under it and beside it
                if (g_current_level->header.field_14 == 2) {
                    g_cell_lights.elements[i].parts[0] += 0.3f;
                    if (y > (unsigned)g_drawn_top)
                        g_cell_lights.elements[i - g_corner_row].parts[0] += 0.1f;
                    if (y < (unsigned)g_drawn_bottom)
                        g_cell_lights.elements[i + g_corner_row].parts[0] += 0.1f;
                    if (x > (unsigned)g_drawn_left) {
                        g_cell_lights.elements[i - 1].parts[0] += 0.1f;
                        if (y > (unsigned)g_drawn_top)
                            g_cell_lights.elements[i - g_corner_row - 1].parts[0] += 0.1f;
                        if (y < (unsigned)g_drawn_bottom)
                            g_cell_lights.elements[i + g_corner_row - 1].parts[0] += 0.1f;
                    }
                    if (x < (unsigned)g_drawn_right) {
                        g_cell_lights.elements[i + 1].parts[0] += 0.1f;
                        if (y > (unsigned)g_drawn_top)
                            g_cell_lights.elements[i - g_corner_row + 1].parts[0] += 0.1f;
                        if (y < (unsigned)g_drawn_bottom)
                            g_cell_lights.elements[i + g_corner_row + 1].parts[0] += 0.1f;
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
    for (i = 0; i < DAT_00a203f4 - g_corner_row - 1; i++) {
        CellLook *cell = &g_cell_looks.elements[i];
        cell->field_10 = 0;
        CellLook *beside = cell + 1;
        CellLook *below = &g_cell_looks.elements[i + g_corner_row];
        CellLook *across = &g_cell_looks.elements[i + g_corner_row + 1];
        if (FUN_005be4d0(cell, beside)) {
            if (FUN_005be4d0(below, across))
                cell->field_10 = FUN_005be4d0(beside, below) ? 3 : 1;
        } else if (FUN_005be4d0(cell, below) && FUN_005be4d0(beside, across))
            cell->field_10 = 2;
    }
    for (i = DAT_00a203f4 - g_corner_row; i < DAT_00a203f4; i++)
        g_cell_looks.elements[i].field_10 = 2;
    for (i = g_corner_row - 1; i < DAT_00a203f4; i += g_corner_row)
        g_cell_looks.elements[i].field_10 = 1;
    g_cell_looks.elements[DAT_00a203f4 - 1].field_10 = 3;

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
    Type_005f3510_matrix camera = g_map_to_camera;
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
            if (!((mark | mark_below | mark_across | mark_beside) & 2)) {
                NEXT_CELL;
                continue;
            }
            int beside = at + 1;
            int below = at + width;
            int opposite = at + 1 + width;
            Type_005f8c60 corners[4];
            float depth;
            if (!(mark & 0x10)) {
                int height = height_at(x, y);
                PLACE(corners[0], height);
                KEPT(corners[0], at, mark);
            } else {
                PLACED(corners[0], at);
                depth = DAT_00a202c4[at].field_0[2];
            }
            if (!(mark_below & 0x10)) {
                int height = height_at(x, y + 1);
                PLACE_BELOW(corners[1], height);
                KEPT(corners[1], below, mark_below);
            } else {
                PLACED(corners[1], below);
            }
            NEXT_CELL;
            if (!(mark_beside & 0x10)) {
                int height = height_at(x + 1, y);
                PLACE(corners[2], height);
                KEPT(corners[2], beside, mark_beside);
            } else {
                PLACED(corners[2], beside);
            }
            if (!(mark_across & 0x10)) {
                int height = height_at(x + 1, y + 1);
                PLACE_BELOW(corners[3], height);
                KEPT(corners[3], opposite, mark_across);
            } else {
                PLACED(corners[3], opposite);
            }
            int cell = DAT_0091c8b8[y][x];
            int image = cell & 0x1ff;
            int turned = cell >> 9 & 7;
            int cut = cell & 0x8000;
            corners[0].field_20[0] = u0[turned];
            corners[0].field_20[1] = v0[turned];
            corners[1].field_20[0] = u1[turned];
            corners[1].field_20[1] = v1[turned];
            corners[2].field_20[0] = u2[turned];
            corners[2].field_20[1] = v2[turned];
            corners[3].field_20[0] = u3[turned];
            corners[3].field_20[1] = v3[turned];
            float right = MOST(MOST(corners[0].field_0.parts[0], corners[1].field_0.parts[0]),
                               MOST(corners[2].field_0.parts[0], corners[3].field_0.parts[0]));
            float left = LEAST(LEAST(corners[0].field_0.parts[0], corners[1].field_0.parts[0]),
                               LEAST(corners[2].field_0.parts[0], corners[3].field_0.parts[0]));
            float bottom = MOST(MOST(corners[0].field_0.parts[1], corners[1].field_0.parts[1]),
                                MOST(corners[2].field_0.parts[1], corners[3].field_0.parts[1]));
            float top = LEAST(LEAST(corners[0].field_0.parts[1], corners[1].field_0.parts[1]),
                              LEAST(corners[2].field_0.parts[1], corners[3].field_0.parts[1]));
            if (left < DAT_009dc7f8 && right > DAT_009dc7f8 && top < DAT_009dc7f4 && bottom > DAT_009dc7f4
                && FUN_005be520(DAT_009dc7f8, DAT_009dc7f4, &DAT_00a308b8, corners[0].field_0.parts[0],
                                corners[0].field_0.parts[1], depth, corners[1].field_0.parts[0],
                                corners[1].field_0.parts[1], depth, corners[2].field_0.parts[0],
                                corners[2].field_0.parts[1], depth, corners[3].field_0.parts[0],
                                corners[3].field_0.parts[1], depth, DAT_009dd0c4)) {
                DAT_009dcd8c = x;
                DAT_009dcd90 = y;
                DAT_009dcd94 = 0;
            }
            int less = (int)(__int64)(g_cell_looks.elements[at].distance / DAT_00751908);
            if (terrains) {
                Texture *looks = DAT_00a20388;
                looks->use(FUN_0056c310(x, y, 0), 0x1000 - less - DAT_00a30880);
            }
            else
                DAT_00a20398->use(image, 0x1000 - less - DAT_00a30880);
            SET_FOG(&corners[0], g_cell_looks.elements[at].fog);
            SET_FOG(&corners[1], g_cell_looks.elements[below].fog);
            SET_FOG(&corners[2], g_cell_looks.elements[beside].fog);
            SET_FOG(&corners[3], g_cell_looks.elements[opposite].fog);
            if (a) {
                corners[0].field_c.set(g_cell_lights.elements[at].red(), g_cell_lights.elements[at].green(),
                                       g_cell_lights.elements[at].blue());
                corners[1].field_c.set(g_cell_lights.elements[below].red(),
                                       g_cell_lights.elements[below].green(),
                                       g_cell_lights.elements[below].blue());
                corners[2].field_c.set(g_cell_lights.elements[beside].red(),
                                       g_cell_lights.elements[beside].green(),
                                       g_cell_lights.elements[beside].blue());
                corners[3].field_c.set(g_cell_lights.elements[opposite].red(),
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
                    FUN_005f8480(corners, x, y, cut, 0);
                FUN_005f8c60(corners, x, y, cut, g_tiles[y][x] >> 22 & 0x1f);
            }
            if (resources) {
                DAT_009dd118(0);
                DAT_00a20384->use(0, 0x1000);
                int amount = g_resources[y][x];
                if (amount && !(part->player->player_bit & DAT_00767f70[0][y >> 2][x >> 2])) {
                    float reach = 32.0f / (amount + 16);
                    float from = (0.5f - reach) * g_texture_scale;
                    float to = (reach + 0.5f) * g_texture_scale;
                    corners[0].field_c.set(full, full, full);
                    corners[1].field_c.set(full, full, full);
                    corners[2].field_c.set(full, full, full);
                    corners[3].field_c.set(full, full, full);
                    corners[0].field_20[0] = from;
                    corners[0].field_20[1] = from;
                    corners[1].field_20[0] = from;
                    corners[1].field_20[1] = to;
                    corners[2].field_20[0] = to;
                    corners[2].field_20[1] = from;
                    corners[3].field_20[0] = to;
                    corners[3].field_20[1] = to;
                    CELL(cut, corners);
                }
                DAT_009dd118(1);
            }
        }
    }
    DAT_009dd118(1);
}

// A corner of the cells in sight, where it's on the screen
__forceinline void corner(Type_005f8c60 *v, int at)
{
    v->field_0.parts[0] = DAT_00a202c4[at].x();
    v->field_0.parts[1] = DAT_00a202c4[at].y();
    v->field_0.parts[2] = DAT_00a202c4[at].z() * DAT_00750f78 + DAT_009dc570;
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
     & 6)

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
    corners[2].field_20[0] = SIDE(x_far * u_x - u_part); \
    double x_near = (float)i - x; \
    double u_near = NEAR(x_near) * u_x; \
    float x_kept = rounded(x_near); \
    corners[0].field_20[0] = SIDE(u_near - u_part); \
    float x_past = rounded((float)i + 1.0f - x); \
    float y_past = rounded((float)j + 1.0f - y); \
    corners[3].field_20[0] = SIDE(x_past * u_x - y_past * u_y); \
    float y_far = rounded((float)j + 1.0f - y); \
    corners[1].field_20[0] = SIDE(u_near - FAR((float)j + 1.0f - y) * u_y); \
    corners[3].field_20[1] = y_past * v_y + x_past * v_x; \
    double v_part = y_near * v_y; \
    corners[2].field_20[1] = x_far * v_x + v_part; \
    double v_near = x_kept * v_x; \
    corners[1].field_20[1] = y_far * v_y + v_near; \
    corners[0].field_20[1] = v_part + v_near;

#define AS_IS(u) (u)
#define MIRRORED(u) (full - (u))

extern "C" void __stdcall FUN_005f7130(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom)
{
    DAT_009dd118(0);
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
    Type_005f8c60 corners[4];
    corners[0].field_c.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[1].field_c.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[2].field_c.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[3].field_c.set(g_colour_scale, g_colour_scale, g_colour_scale);
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_corner_row - g_drawn_left + i;
                corner(&corners[0], at);
                corner(&corners[1], at + g_corner_row);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_corner_row + 1);
                TURNED_UV(AS_IS, (double), (double));
                CELL(DAT_0091c8b8[j][i] & 0x8000, corners);
            }
        }
    }
    DAT_009dd118(1);
}

// The colour of a corner of the cells in sight, and an alpha
#define LIT(v, at) \
    v.field_c.set(g_cell_lights.elements[at].red(), g_cell_lights.elements[at].green(), g_cell_lights.elements[at].blue()); \
    v.field_c.parts[3] = alpha

extern "C" void __stdcall FUN_005f7770(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom,
                                       const Colour *color, int fogged)
{
    DAT_009dd118(0);
    float full = g_texture_scale;
    TURN(angle, left, top, right, bottom);
    IN_SIGHT(x1, y1, x2, y2);
    Type_005f8c60 corners[4];
    corners[0].field_c = *color;
    corners[1].field_c = *color;
    corners[2].field_c = *color;
    corners[3].field_c = *color;
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_corner_row - g_drawn_left + i;
                corner(&corners[0], at);
                corner(&corners[1], at + g_corner_row);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_corner_row + 1);
                CLEAR_FOG(corners, fogged);
                TURNED_UV(MIRRORED, rounded, rounded);
                CELL_BY(SEND_FADED, DAT_0091c8b8[j][i] & 0x8000, corners);
            }
        }
    }
    DAT_009dd118(1);
}

extern "C" void __stdcall FUN_005f7de0(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                       float left, float top, float right, float bottom,
                                       float alpha, int fogged)
{
    DAT_009dd118(0);
    float full = g_texture_scale;
    TURN(angle, left, top, right, bottom);
    IN_SIGHT(x1, y1, x2, y2);
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_corner_row - g_drawn_left + i;
                Type_005f8c60 corners[4];
                corner(&corners[0], at);
                corner(&corners[1], at + g_corner_row);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_corner_row + 1);
                CLEAR_FOG(corners, fogged);
                TURNED_UV(MIRRORED, (double), rounded);
                LIT(corners[0], at);
                LIT(corners[1], at + g_corner_row);
                LIT(corners[2], at + 1);
                LIT(corners[3], at + g_corner_row + 1);
                CELL_BY(SEND_FADED, DAT_0091c8b8[j][i] & 0x8000, corners);
            }
        }
    }
    DAT_009dd118(1);
}

Class_0073aec0 *Class_0073aec0::FUN_005f4b50(unsigned flags)
{
    field_2c.release();
    field_2c.buffer = 0;
    set_vftable(this, &Class_0073acdc::vftable);
    if (field_14)
        field_14->less();
    if (field_10)
        field_10->less();
    field_8.release();
    field_8.buffer = 0;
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

extern "C" int __stdcall FUN_005be520(float x, float y, float *nearest, float x0, float y0, float z0,
                                      float x1, float y1, float z1, float x2, float y2, float z2,
                                      float x3, float y3, float z3, int glide)
{
    if (!DAT_00a308a8)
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
