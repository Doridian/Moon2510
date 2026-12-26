#include "scaled.h"
#include "error.h"
#include <algorithm>
#include <GL/gl.h>
#ifndef __APPLE__
#include <GL/glext.h>
#else                                   // Apple's has no such types, and the older names
#define PFNGLGENFRAMEBUFFERSPROC decltype(&glGenFramebuffersEXT)
#define PFNGLDELETEFRAMEBUFFERSPROC decltype(&glDeleteFramebuffersEXT)
#define PFNGLBINDFRAMEBUFFERPROC decltype(&glBindFramebufferEXT)
#define PFNGLGENRENDERBUFFERSPROC decltype(&glGenRenderbuffersEXT)
#define PFNGLDELETERENDERBUFFERSPROC decltype(&glDeleteRenderbuffersEXT)
#define PFNGLBINDRENDERBUFFERPROC decltype(&glBindRenderbufferEXT)
#define PFNGLRENDERBUFFERSTORAGEPROC decltype(&glRenderbufferStorageEXT)
#define PFNGLFRAMEBUFFERRENDERBUFFERPROC decltype(&glFramebufferRenderbufferEXT)
#define PFNGLCHECKFRAMEBUFFERSTATUSPROC decltype(&glCheckFramebufferStatusEXT)
#define PFNGLBLITFRAMEBUFFERPROC decltype(&glBlitFramebufferEXT)
#endif

namespace platform {

// What's drawn on in the window's place: a picture of the game's size
static struct {
    GLuint buffer;                      // 0: there's none
    GLuint parts[2];                    // its colours, its depth and stencil
    WindowSize size;
    WindowSize refused;                 // the size this OpenGL couldn't make last
} picture_buffer;
static bool bound;                      // the game draws on it, not on the window

static struct {
    PFNGLGENFRAMEBUFFERSPROC gen;
    PFNGLDELETEFRAMEBUFFERSPROC drop;
    PFNGLBINDFRAMEBUFFERPROC bind;
    PFNGLGENRENDERBUFFERSPROC gen_part;
    PFNGLDELETERENDERBUFFERSPROC drop_part;
    PFNGLBINDRENDERBUFFERPROC bind_part;
    PFNGLRENDERBUFFERSTORAGEPROC store_part;
    PFNGLFRAMEBUFFERRENDERBUFFERPROC put_part;
    PFNGLCHECKFRAMEBUFFERSTATUSPROC check;
    PFNGLBLITFRAMEBUFFERPROC copy;
    void (APIENTRY *view)(GLint, GLint, GLsizei, GLsizei);
    void (APIENTRY *scissor)(GLint, GLint, GLsizei, GLsizei);
    void (APIENTRY *push)(GLbitfield);
    void (APIENTRY *pop)();
    void (APIENTRY *disable)(GLenum);
    void (APIENTRY *colour)(GLfloat, GLfloat, GLfloat, GLfloat);
    void (APIENTRY *mask)(GLboolean, GLboolean, GLboolean, GLboolean);
    void (APIENTRY *clear)(GLbitfield);
} gl;

template <class Function>
static bool find(const char *name, Function *&to)
{
    to = (Function *)gl_function(name);
    return to != nullptr;
}

static bool find_functions()
{
    return find("glGenFramebuffers", gl.gen) && find("glDeleteFramebuffers", gl.drop)
        && find("glBindFramebuffer", gl.bind) && find("glGenRenderbuffers", gl.gen_part)
        && find("glDeleteRenderbuffers", gl.drop_part) && find("glBindRenderbuffer", gl.bind_part)
        && find("glRenderbufferStorage", gl.store_part)
        && find("glFramebufferRenderbuffer", gl.put_part)
        && find("glCheckFramebufferStatus", gl.check) && find("glBlitFramebuffer", gl.copy)
        && find("glPushAttrib", gl.push) && find("glPopAttrib", gl.pop)
        && find("glDisable", gl.disable) && find("glClearColor", gl.colour)
        && find("glColorMask", gl.mask) && find("glClear", gl.clear);
}

static bool same(WindowSize a, WindowSize b) { return a.width == b.width && a.height == b.height; }

// A context's own size is the window's as it's first made current, which may
// be on its way to another
void scaled_start(WindowSize picture)
{
    picture_buffer = {};                // (the one before went with its context)
    bound = false;
    if (!find("glViewport", gl.view) || !find("glScissor", gl.scissor))
        return;
    gl.view(0, 0, picture.width, picture.height);
    gl.scissor(0, 0, picture.width, picture.height);
}

static void delete_buffer()
{
    if (!picture_buffer.buffer)
        return;
    gl.drop(1, &picture_buffer.buffer);
    gl.drop_part(2, picture_buffer.parts);
    picture_buffer.buffer = 0;
}

static bool make_buffer(WindowSize size)
{
    if (same(size, picture_buffer.refused))
        return false;                   // said once, not each frame
    picture_buffer.refused = size;
    if (!find_functions()) {
        log_line("this OpenGL driver can't scale the picture to the window");
        return false;
    }
    delete_buffer();
    GLuint *parts = picture_buffer.parts;
    gl.gen(1, &picture_buffer.buffer);
    gl.bind(GL_FRAMEBUFFER, picture_buffer.buffer);
    gl.gen_part(2, parts);
    gl.bind_part(GL_RENDERBUFFER, parts[0]);
    gl.store_part(GL_RENDERBUFFER, GL_RGBA8, size.width, size.height);
    gl.put_part(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, parts[0]);
    gl.bind_part(GL_RENDERBUFFER, parts[1]);
    gl.store_part(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, size.width, size.height);
    gl.put_part(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, parts[1]);
    if (gl.check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        log_line("this OpenGL driver can't scale the picture to the window (%x)", gl.check(GL_FRAMEBUFFER));
        gl.bind(GL_FRAMEBUFFER, 0);
        delete_buffer();
        return false;
    }
    picture_buffer.size = size;
    picture_buffer.refused = {};
    return true;
}

void scaled_frame(WindowSize picture, WindowSize window)
{
    if (!bound || !window.width || !window.height)
        return;
    int width = window.width, height = window.height;
    if ((long long)width * picture.height > (long long)height * picture.width)
        width = (int)((long long)height * picture.width / picture.height);
    else
        height = (int)((long long)width * picture.height / picture.width);
    int left = (window.width - width) / 2, bottom = (window.height - height) / 2;
    gl.push(GL_COLOR_BUFFER_BIT | GL_SCISSOR_BIT | GL_VIEWPORT_BIT);
    gl.bind(GL_DRAW_FRAMEBUFFER, 0);
    gl.disable(GL_SCISSOR_TEST);
    gl.mask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl.colour(0, 0, 0, 1);
    gl.clear(GL_COLOR_BUFFER_BIT);
    gl.copy(0, 0, picture.width, picture.height, left, bottom, left + width, bottom + height,
            GL_COLOR_BUFFER_BIT, GL_LINEAR);
    gl.bind(GL_FRAMEBUFFER, picture_buffer.buffer);    // (whose state is given back)
    gl.pop();
}

void scaled_next(WindowSize picture, WindowSize window)
{
    bool wanted = !same(picture, window);
    if (wanted && (!picture_buffer.buffer || !same(picture_buffer.size, picture))
        && !make_buffer(picture))
        wanted = false;
    if (wanted || bound)
        gl.bind(GL_FRAMEBUFFER, wanted ? picture_buffer.buffer : 0);
    bound = wanted;
}

}
