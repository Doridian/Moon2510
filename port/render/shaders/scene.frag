#version 450
// A pixel of the game's triangles: texture by colour, then the fog over it

layout(set = 0, binding = 0) uniform texture2D picture;
layout(set = 1, binding = 0) uniform sampler sampling;
layout(set = 2, binding = 0) uniform Common {
    vec4 to_screen;
    vec4 fog_colour;
};

layout(location = 0) in vec4 colour;
layout(location = 1) in vec2 in_texture;
layout(location = 2) in float not_fog;

layout(location = 0) out vec4 drawn;

void main()
{
    vec4 lit = texture(sampler2D(picture, sampling), in_texture) * colour;
    drawn = vec4(mix(fog_colour.rgb, lit.rgb, clamp(not_fog, 0.0, 1.0)), lit.a);
}
