#version 330 core

layout(location = 0) in vec2 coord;
layout(location = 1) in vec3 vertColor;

out vec3 fragColor;

void main()
{
    gl_Position = vec4(coord, 0.0, 1.0);
    fragColor = vertColor;
}