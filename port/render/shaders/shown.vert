#version 450
// The finished picture on the window: one triangle that covers all of it. The
// picture's rows go up, the window's down

layout(location = 0) out vec2 in_picture;

void main()
{
    in_picture = vec2(gl_VertexIndex == 1 ? 2.0 : 0.0, gl_VertexIndex == 2 ? 2.0 : 0.0);
    gl_Position = vec4(in_picture.x * 2.0 - 1.0, 1.0 - in_picture.y * 2.0, 0.0, 1.0);
}
