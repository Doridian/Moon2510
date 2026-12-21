// OpenGL's entry points as the game calls them: through the slots that
// LoadOpenGL (0x5c2750) fills from opengl32.dll by g_OpenGLProcs' (name,
// slot) pairs. Only the slots the OpenGL renderer uses are declared, each
// named after its string (config/symbols.tsv).
#ifndef E2150_OPENGLPROCS_H
#define E2150_OPENGLPROCS_H

#include <windows.h>
#include <gl/gl.h>

extern "C" BOOL (WINAPI *g_wglSwapBuffers)(HDC dc);
extern "C" int (WINAPI *g_wglChoosePixelFormat)(HDC dc, const PIXELFORMATDESCRIPTOR *format);
extern "C" int (WINAPI *g_wglDescribePixelFormat)(HDC dc, int index, UINT size,
                                                  PIXELFORMATDESCRIPTOR *format);
extern "C" BOOL (WINAPI *g_wglMakeCurrent)(HDC dc, HGLRC context);
extern "C" HDC (WINAPI *g_wglGetCurrentDC)();
extern "C" BOOL (WINAPI *g_wglDeleteContext)(HGLRC context);
extern "C" HGLRC (WINAPI *g_wglCreateContext)(HDC dc);

extern "C" void (APIENTRY *g_glBegin)(GLenum mode);
extern "C" void (APIENTRY *g_glEnd)();
extern "C" void (APIENTRY *g_glVertex3f)(GLfloat x, GLfloat y, GLfloat z);
extern "C" void (APIENTRY *g_glVertex3fv)(const GLfloat *v);
extern "C" void (APIENTRY *g_glTexCoord2f)(GLfloat s, GLfloat t);
extern "C" void (APIENTRY *g_glTexCoord2fv)(const GLfloat *v);
extern "C" void (APIENTRY *g_glColor3f)(GLfloat red, GLfloat green, GLfloat blue);
extern "C" void (APIENTRY *g_glColor3fv)(const GLfloat *v);
extern "C" void (APIENTRY *g_glColor4f)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
extern "C" void (APIENTRY *g_glColor4fv)(const GLfloat *v);

extern "C" void (APIENTRY *g_glEnable)(GLenum cap);
extern "C" void (APIENTRY *g_glDisable)(GLenum cap);
extern "C" void (APIENTRY *g_glBlendFunc)(GLenum sfactor, GLenum dfactor);
extern "C" void (APIENTRY *g_glDepthFunc)(GLenum func);
extern "C" void (APIENTRY *g_glDepthMask)(GLboolean flag);
extern "C" void (APIENTRY *g_glShadeModel)(GLenum mode);
extern "C" void (APIENTRY *g_glFogfv)(GLenum pname, const GLfloat *params);

extern "C" void (APIENTRY *g_glGenTextures)(GLsizei n, GLuint *textures);
extern "C" void (APIENTRY *g_glDeleteTextures)(GLsizei n, const GLuint *textures);
extern "C" void (APIENTRY *g_glBindTexture)(GLenum target, GLuint texture);
extern "C" void (APIENTRY *g_glTexImage2D)(GLenum target, GLint level, GLint components,
                                           GLsizei width, GLsizei height, GLint border,
                                           GLenum format, GLenum type, const GLvoid *pixels);
extern "C" void (APIENTRY *g_glTexParameterf)(GLenum target, GLenum pname, GLfloat param);
extern "C" void (APIENTRY *g_glTexEnvf)(GLenum target, GLenum pname, GLfloat param);

extern "C" void (APIENTRY *g_glClear)(GLbitfield mask);
extern "C" void (APIENTRY *g_glClearColor)(GLclampf red, GLclampf green, GLclampf blue,
                                           GLclampf alpha);
extern "C" void (APIENTRY *g_glClearDepth)(GLclampd depth);
extern "C" void (APIENTRY *g_glFinish)();
extern "C" void (APIENTRY *g_glReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height,
                                           GLenum format, GLenum type, GLvoid *pixels);
extern "C" void (APIENTRY *g_glMatrixMode)(GLenum mode);
extern "C" void (APIENTRY *g_glLoadIdentity)();
extern "C" void (APIENTRY *g_glOrtho)(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top,
                                      GLdouble znear, GLdouble zfar);
extern "C" const GLubyte *(APIENTRY *g_glGetString)(GLenum name);

// opengl32.dll loaded and the slots filled; UnloadOpenGL frees it
extern "C" int __stdcall LoadOpenGL(const char *name);
extern "C" void UnloadOpenGL();

#endif
