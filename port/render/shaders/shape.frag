#version 450
#extension GL_EXT_samplerless_texture_functions : require
// A pixel of the picture where flat shapes are laid on it: thin inside one, a bright line along
// its edge, and a dark rim outside, which shows it on bright ground too

layout(set = 0, binding = 0) uniform texture2D shapes;  // each pixel's colour and number, 0 for none

// The same at each corner (device.h's Shape)
layout(location = 0) in vec4 how_much;  // is seen of the inside, the line and the rim
layout(location = 1) in vec2 widths;    // the line's and the rim's, in pixels
layout(location = 2) in float smoothed; // 1 if edges are to be smooth

layout(location = 0) out vec4 drawn;

const ivec2 BESIDE[4] = ivec2[4](ivec2(1, 0), ivec2(0, 1), ivec2(-1, 0), ivec2(0, -1));

vec4 shape_at(ivec2 at) { return texelFetch(shapes, clamp(at, ivec2(0), textureSize(shapes, 0) - 1), 0); }

// The colour there by how much of it is seen, and that
vec4 look_at(ivec2 at)
{
    vec4 own = shape_at(at);
    int wide = int((own.a > 0.0 ? widths.x : widths.y) + 0.5);
    bool is_edge = false;
    for (int i = 0; i < 4; i++)
        is_edge = is_edge || shape_at(at + BESIDE[i] * wide).a != own.a;
    float seen = own.a > 0.0 ? (is_edge ? how_much.y : how_much.x) : (is_edge ? how_much.z : 0.0);
    return vec4(own.rgb * seen, seen);
}

void main()
{
    ivec2 at = ivec2(gl_FragCoord.xy);
    vec4 seen = look_at(at);
    if (smoothed > 0.5) {
        // Half of it the pixel's own, the rest its neighbours'
        seen *= 4.0;
        for (int i = 0; i < 4; i++)
            seen += look_at(at + BESIDE[i]);
        seen /= 8.0;
    }
    drawn = vec4(seen.rgb / max(seen.a, 0.001), seen.a * how_much.a);
}
