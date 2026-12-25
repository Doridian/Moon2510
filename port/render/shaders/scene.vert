#version 450
// A corner of the game's triangles: it's on the screen already

layout(location = 0) in vec3 place;
layout(location = 1) in vec4 colour;
layout(location = 2) in vec2 in_texture;
layout(location = 3) in float not_fog;

layout(set = 2, binding = 0) uniform Common {
    vec4 to_screen;                     // scale, offset
    vec4 fog_colour;
};

layout(location = 0) out vec4 out_colour;
layout(location = 1) out vec2 out_in_texture;
layout(location = 2) out float out_not_fog;

void main()
{
    // Rounded after the multiplication and after the addition, as OpenGL's matrix
    // does it: one rounding for both puts some corners on the next 256th of a
    // pixel, and what's drawn between them is another 255th of a colour
    precise vec2 scaled = place.xy * to_screen.xy;
    precise vec2 moved = scaled + to_screen.zw;
    gl_Position = vec4(moved, place.z, 1.0);
    // Held to 0 to 1 at the corners, not between them, as OpenGL does it
    out_colour = clamp(colour, 0.0, 1.0);
    out_in_texture = in_texture;
    out_not_fog = not_fog / 255.0;
}
