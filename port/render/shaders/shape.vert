#version 450
// A corner of a model that's drawn as a flat shape (device.h's Shape): where model.vert
// puts it, with nothing of the light

layout(location = 0) in vec3 place;

layout(set = 2, binding = 0) uniform Common {
    vec4 to_screen;                     // scale, offset
    vec4 fog_colour;
};

struct Scene {
    float tile_pixels, middle_x, middle_y;
    float light_share;
    float depth_scale, depth_offset;
    float unlit_brightness;
    uint first_cell;
    vec4 sun, sun_in_water, ambient_in_water;
    int cell_offset, cells_in_row, cell_count;
    int unused;
};

struct Place {
    vec4 across, up, away;
    vec4 map_x, map_y;
    vec4 sun_direction;
    vec4 colour;                        // and the shape's number, 1 to 255 of 255
    uint scene;
    uint is_unlit, is_fogged;
    float away_rest;
};

layout(std430, set = 3, binding = 0) readonly buffer Scenes { Scene scenes[]; };
layout(std430, set = 3, binding = 1) readonly buffer Places { Place places[]; };

layout(location = 0) flat out vec4 out_colour;

void main()
{
    Place model = places[gl_InstanceIndex];
    Scene scene = scenes[model.scene];
    vec4 from = vec4(place, 1.0);
    float away = dot(model.away, from);
    vec2 pixel = vec2(dot(model.across, from), dot(model.up, from)) * scene.tile_pixels
        + vec2(scene.middle_x, scene.middle_y) * away;
    // (the card divides by how far it is, and leaves out what's behind the camera)
    gl_Position = vec4(pixel * to_screen.xy + to_screen.zw * away, 0.0, away);
    out_colour = model.colour;
}
