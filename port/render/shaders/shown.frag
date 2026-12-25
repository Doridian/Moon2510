#version 450

layout(set = 0, binding = 0) uniform texture2D picture;
layout(set = 1, binding = 0) uniform sampler sampling;

layout(location = 0) in vec2 in_picture;
layout(location = 0) out vec4 shown;

void main()
{
    shown = vec4(texture(sampler2D(picture, sampling), in_picture).rgb, 1.0);
}
