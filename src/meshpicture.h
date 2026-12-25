// The meshes in a button drawn (src/meshpicture.cpp), in the order they're
// called.
#ifndef E2150_MESHPICTURE_H
#define E2150_MESHPICTURE_H

#include <windows.h>

struct Mesh;

// Their light: everywhere and the sun's, as colours, and the way to the sun
extern "C" void __stdcall light_button_scene(unsigned ambient, unsigned sun, float x, float y, float z);
// A design's nine meshes at a place on the screen, by a camera of their own:
// whether the mouse is on them
extern "C" int __stdcall draw_button_design(Mesh **meshes, const RECT *place, float distance,
                                            float angle, float slope, float x, float y, float z,
                                            float right, float down, int image);
// One more, turned and moved from there: whether the mouse is on it
extern "C" int __stdcall draw_added_button_mesh(Mesh *mesh, float turn, float lean, float roll,
                                                float x, float y, float z);
// The end of it: the view there was before is used again
extern "C" void __stdcall end_button_scene(const RECT *place);

#endif
