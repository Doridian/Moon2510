// What the meshes' vertices (src/meshproject.cpp) and the ground (src/grounddraw.cpp)
// are put on the screen by.
#ifndef E2150_PROJECTION_H
#define E2150_PROJECTION_H

// A matrix: a row is an axis' image, the last the translation
struct AxisMatrix {
    float rows[4][4];
};

extern "C" AxisMatrix g_map_to_camera;            // the map's to the camera
extern "C" float g_tile_pixels;                 // pixels at depth 1
extern "C" float g_screen_middle_x;             // the middle of the screen
extern "C" float g_screen_middle_y;

// The depth range: z * scale + offset
extern "C" float g_depth_scale;         // the scale
extern "C" float g_depth_offset;        // the offset

// The mouse on the screen
extern "C" float g_mouse_screen_x;
extern "C" float g_mouse_screen_y;

// A vertex's fog, of which the game works out how much each cell in sight has
// (find_cell_fog): 255 none, 0 nothing else
#define NO_FOG 255.0f
#define SET_FOG(v, amount) (v)->fog = amount
#define SET_ALPHA(v, alpha) (v)->colour.parts[3] = alpha

// A colour's parts held to 0 to 1
template <class Blue>
inline void clamp(float *red, float *green, Blue *blue)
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

#endif
