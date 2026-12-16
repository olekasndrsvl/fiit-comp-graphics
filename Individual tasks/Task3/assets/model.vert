#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 normal;

out vec3 worldPosition;
uniform float aspect;
out vec2 texCoord;
out vec3 worldNormal;

void main()
{
    texCoord = uv;
    worldNormal = normal;
    worldPosition = position;
    float distanceZ = max(12.7, 16.0 / aspect);
    mat4 view = mat4(
        1, 0, 0, 0,
        0, 0.96, 0.28, 0,
        0, -0.28, 0.96, 0,
        0, -3.2, -distanceZ, 1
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

    gl_Position = projection * view * vec4(position, 1.0);
}