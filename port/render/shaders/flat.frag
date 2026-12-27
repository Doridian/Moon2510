#version 450
// A pixel of a flat shape: its colour and its number

layout(location = 0) flat in vec4 colour;
layout(location = 0) out vec4 drawn;

void main() { drawn = colour; }
