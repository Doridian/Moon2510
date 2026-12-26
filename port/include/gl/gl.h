// Ours, for src/ built natively (docs/PORT.md)
#ifdef __APPLE__                        // (its file system takes GL/gl.h for this file too)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#ifndef APIENTRY
#define APIENTRY
#endif
#else
#include <GL/gl.h>
#endif
