#include "scaled.h"
#include "error.h"
#include <algorithm>
#include <GL/gl.h>
#include <GL/glext.h>

namespace platform {

static GLuint drawn;                    // what's drawn on in the window's place, 0: the window
static WindowSize drawn_size;
static bool bound;                      // the game draws on it

static struct {
    PFNGLGENFRAMEBUFFERSPROC gen;
    PFNGLBINDFRAMEBUFFERPROC bind;
    PFNGLGENRENDERBUFFERSPROC gen_part;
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

static bool same(WindowSize a, WindowSize b) { return a.width == b.width && a.height == b.height; }

// A context's own size is the window's as it's first made current, which may
// be on its way to another
void scaled_start(WindowSize picture)
{
    drawn = 0;
    bound = false;
    if (!find("glViewport", gl.view) || !find("glScissor", gl.scissor))
        return;
    gl.view(0, 0, picture.width, picture.height);
    gl.scissor(0, 0, picture.width, picture.height);
}

static bool make(WindowSize size)
{
    static bool said;
    if (!find("glGenFramebuffers", gl.gen) || !find("glBindFramebuffer", gl.bind)
        || !find("glGenRenderbuffers", gl.gen_part) || !find("glBindRenderbuffer", gl.bind_part)
        || !find("glRenderbufferStorage", gl.store_part)
        || !find("glFramebufferRenderbuffer", gl.put_part)
        || !find("glCheckFramebufferStatus", gl.check) || !find("glBlitFramebuffer", gl.copy)
        || !find("glPushAttrib", gl.push) || !find("glPopAttrib", gl.pop)
        || !find("glDisable", gl.disable) || !find("glClearColor", gl.colour)
        || !find("glColorMask", gl.mask) || !find("glClear", gl.clear)) {
        if (!said)
            log_line("this OpenGL can't draw the picture in another size");
        said = true;
        return false;
    }
    GLuint parts[2];
    gl.gen(1, &drawn);
    gl.bind(GL_FRAMEBUFFER, drawn);
    gl.gen_part(2, parts);
    gl.bind_part(GL_RENDERBUFFER, parts[0]);
    gl.store_part(GL_RENDERBUFFER, GL_RGBA8, size.width, size.height);
    gl.put_part(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, parts[0]);
    gl.bind_part(GL_RENDERBUFFER, parts[1]);
    gl.store_part(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, size.width, size.height);
    gl.put_part(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, parts[1]);
    if (gl.check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        log_line("this OpenGL can't draw the picture in another size (%x)", gl.check(GL_FRAMEBUFFER));
        gl.bind(GL_FRAMEBUFFER, 0);
        drawn = 0;
        return false;
    }
    drawn_size = size;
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
    gl.bind(GL_FRAMEBUFFER, drawn);     // (whose state is given back)
    gl.pop();
}

void scaled_next(WindowSize picture, WindowSize window)
{
    bool wanted = !same(picture, window);
    static WindowSize was; if (!same(was, window)) { log_line("DEBUG %d %d in %d %d", picture.width, picture.height, window.width, window.height); was = window; }
    if (wanted && (!drawn || !same(drawn_size, picture)) && !make(picture))
        wanted = false;
    if (wanted || bound)
        gl.bind(GL_FRAMEBUFFER, wanted ? drawn : 0);
    bound = wanted;
}

}
