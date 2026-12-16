#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
out vec2 texCoord;

uniform float aspect;

void main()
{
    texCoord = uv;
    float angle = radians(45.0);
    float c = cos(angle);
    float s = sin(angle);
    mat4 model = mat4(
        1, 0, 0, 0,
        0, c, s, 0,
        0, -s, c, 0,
        0, 0, 0, 1
    );

    float distanceZ = 3.1 * max(1.0, 1.0 / aspect);
    mat4 view = mat4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, -distanceZ, 1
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
}