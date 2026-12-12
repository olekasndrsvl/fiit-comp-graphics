#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
out vec3 vertexColor;
uniform vec2 scale;
uniform float aspect;
void main()
{
    mat4 scaling = mat4(
        scale.x, 0, 0, 0,
        0, scale.y, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    );

    mat4 projection = mat4(
        1.0 / aspect, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    );
    gl_Position = projection * scaling * vec4(position, 1.0);
    vertexColor = color;
}
