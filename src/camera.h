// What src/camera.cpp does with the cameras and the views that show them, for
// the files that move them or ask where they are. A camera is its index in
// g_camera_records, a view its index in g_drawn_view_list (src/view.h, which
// has the functions that put one, send it on its way and keep it).
#ifndef E2150_CAMERA_H
#define E2150_CAMERA_H

#include <windows.h>

// A view told its place and its camera, its camera alone, and that it's shown
// or not
extern "C" void __stdcall place_view_called(int view, const RECT *place, int camera);
extern "C" void __stdcall set_view_camera(int view, int camera);
extern "C" void __stdcall set_view_shown(int view, int shown);
// The view that's drawn from now on
extern "C" int __stdcall use_view(int view);

// A camera put over a tile of a level, now or bit by bit; -1 leaves a value as
// it is
extern "C" void __stdcall move_camera(int camera, int level, int x, int y, int layer, int at_once);
// Where the camera is, in tiles
extern "C" void __stdcall camera_place(float *x, float *y, float *z);
// A view's camera's angle in 256ths of a turn, for the compass
extern "C" int __stdcall view_angle_256(int view);

// The camera's matrix, made again from its record
extern "C" void make_camera_matrix();
// Whether its distance follows from its slope
extern "C" int distance_follows_slope();
extern "C" void __stdcall set_distance_follows_slope(int set);

#endif
