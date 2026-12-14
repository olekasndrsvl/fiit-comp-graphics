#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
layout(location = 2) in vec2 texCoord;

out vec3 vertexColor;
out vec2 TexCoord;

uniform vec3 offset;
uniform float aspect;

void main()
{
    float ax = radians(-18.0);
    float ay = radians(28.0);

    mat4 rotationX = mat4(
        1, 0,       0,       0,
        0, cos(ax), sin(ax), 0,
        0, -sin(ax), cos(ax), 0,
        0, 0,       0,       1
    );

    mat4 rotationY = mat4(
        cos(ay), 0, -sin(ay), 0,
        0,       1, 0,        0,
        sin(ay), 0, cos(ay),  0,
        0,       0, 0,        1
    );

    mat4 translation = mat4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        offset.x, offset.y, offset.z, 1
    );

    mat4 model = translation * rotationY * rotationX;

    mat4 view = mat4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, -5, 1
    );

    float nearPlane = 0.1;
    float farPlane = 100.0;
    float f = 1.0 / tan(radians(45.0) / 2.0);

    mat4 projection = mat4(
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, -(farPlane + nearPlane) / (farPlane - nearPlane), -1,
        0, 0, -2.0 * farPlane * nearPlane / (farPlane - nearPlane), 0
    );

    gl_Position = projection * view * model * vec4(position, 1.0);

    vertexColor = color;
    TexCoord = texCoord;
}