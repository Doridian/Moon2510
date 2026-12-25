#version 450
// The finished picture on the window: one triangle that covers all of it

layout(location = 0) out vec2 in_picture;

void main()
{
    in_picture = vec2(gl_VertexIndex == 1 ? 2.0 : 0.0, gl_VertexIndex == 2 ? 2.0 : 0.0);
    gl_Position = vec4(in_picture * 2.0 - 1.0, 0.0, 1.0);
}
